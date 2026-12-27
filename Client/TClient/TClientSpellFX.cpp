#include "stdafx.h"
#include "TClientWnd.h"
#include "TClient.h"

namespace
{
	using namespace SpellFX;

	bool isCaster(CTClientObjBase* obj)
	{
		return obj && (obj->m_bType == OT_PC || obj->m_bType == OT_SELF || obj->m_bType == OT_RECALL);
	}

	void atHands(Event& e, CTClientObjBase* obj)
	{
		const float angle = float(obj->m_wDIR) * D3DX_PI / 900.f;
		e.x = obj->GetPositionX() - .45f * sinf(angle);
		e.y = obj->GetPositionY() + obj->m_fSizeY * .64f;
		e.z = obj->GetPositionZ() - .45f * cosf(angle);
	}
}

void CTClientGame::AddSpellPulse(CTClientObjBase* caster, LPTSKILL skill, SpellFX::Phase phase,
	CTClientObjBase* target, const D3DXVECTOR3* ground)
{
	using namespace SpellFX;
	if (!isCaster(caster) || !skill) return;
	const School element = school(skill->m_wSkillID, skill->m_bKind, caster->m_bClassID);
	if (element == School::None) return;

	const bool local = caster == m_pMainChar;
	auto* anchor = target ? target : caster;
	if (!anchor->m_bSFX || anchor->m_bGARBAGE || anchor->m_bGMHide ||
		(anchor != m_pMainChar && !CanDetect(m_pMainChar, anchor))) return;

	DWORD duration = 260;
	const auto pos = ground ? *ground : anchor->GetPosition();
	Event e = {element, phase, pos.x, pos.y, pos.z, 1.f, 0.f,
		float((skill->m_wSkillID * 37u + caster->m_dwID * 13u) % 251u), local ? 1.f : .65f};
	switch (phase)
	{
	case Phase::Charge:
		duration = local ? m_dwMaxChargeTick : skill->m_dwSpellTick;
		if (!duration || !skill->m_dwSpellTick) return;
		break;
	case Phase::Release:
		atHands(e, caster);
		e.radius = .72f;
		break;
	case Phase::Ground:
		duration = element == School::Frost ? 1450 : 850;
		e.radius = min(5.f, max(1.f, skill->m_fAtkRange * .45f));
		break;
	case Phase::Impact:
		duration = element == School::Frost ? 1150 : 560;
		e.radius = min(1.7f, max(.85f, anchor->m_fSizeY * .66f));
		// Area hits and periodic effects should not flood a group with full-size pulses.
		if (skill->m_fAtkRange > 0.f || (!skill->m_bKind && skill->m_wSkillID != 34))
			e.strength *= .52f;
		break;
	default: return;
	}
	if (skill->m_wSkillID == 34) e.strength *= .62f;

	// One charge per actor. Repeated acknowledgements never keep a cancelled charge alive.
	if (phase == Phase::Charge || phase == Phase::Release)
	{
		for (auto& pulse : m_spellPulses)
			if (pulse.event.phase == Phase::Charge && pulse.casterID == caster->m_dwID &&
				pulse.casterType == caster->m_bType)
				pulse.duration = 0;
	}
	if (m_spellPulses.size() >= 64)
	{
		auto it = m_spellPulses.begin();
		while (it != m_spellPulses.end() && it->local) ++it;
		if (it == m_spellPulses.end() && !local) return;
		m_spellPulses.erase(it == m_spellPulses.end() ? m_spellPulses.begin() : it);
	}
	m_spellPulses.push_back({e, m_vKEY.m_dwTick, duration, caster->m_dwID, caster->m_bType,
		skill->m_bActionID[TSKILLACTION_SPELL], local});
}

void CTClientGame::CollectSpellFX(SpellFX::Frame& frame)
{
	using namespace SpellFX;
	frame.quality = CTachyonSFX::GetSystemOptionLOD();
	if (m_actionCamera.active)
	{
		const CPoint aim = CrosshairPosition();
		frame.aimX = float(aim.x) / max(1.f, float(m_pDevice->m_option.m_dwScreenX));
		frame.aimY = float(aim.y) / max(1.f, float(m_pDevice->m_option.m_dwScreenY));
	}

	auto submit = [&](Event e, bool local)
	{
		const D3DXVECTOR3 offset = D3DXVECTOR3(e.x, e.y, e.z) - m_pCamera->m_vPosition;
		const float dist = D3DXVec3LengthSq(&offset);
		if (!(dist < 60.f * 60.f)) return;
		e.strength *= min(1.f, (3600.f - dist) / 1600.f);
		const D3DXVECTOR3 forward = m_pCamera->m_vTarget - m_pCamera->m_vPosition;
		if (D3DXVec3Dot(&offset, &forward) <= 0.f) return;
		const float priority = e.phase == Phase::Impact ? 0.f : 1000.f;
		frame.offer(e, (local ? 5000.f : 0.f) + priority - dist);
	};

	auto out = m_spellPulses.begin();
	for (const auto& pulse : m_spellPulses)
	{
		DWORD age = m_vKEY.m_dwTick - pulse.start;
		Event e = pulse.event;
		if (e.phase == Phase::Charge)
		{
			auto* obj = pulse.local ? m_pMainChar : FindOBJ(pulse.casterID, pulse.casterType);
			if (!obj || obj->IsDead() || !obj->m_bSFX || obj->m_bGARBAGE) continue;
			if (pulse.local)
			{
				if (!m_bCHARGE || m_eCHARGETYPE != TCHARGETYPE_SKILL) continue;
				age = m_dwChargeTick;
			}
			else if (obj->m_bAction != pulse.action || obj->m_bGMHide || !CanCharacterSee(m_pMainChar, obj)) continue;
			atHands(e, obj);
		}
		if (age >= pulse.duration) continue;
		e.progress = float(age) / float(pulse.duration);
		submit(e, pulse.local);
		*out++ = pulse;
	}
	m_spellPulses.erase(out, m_spellPulses.end());

	// The simulated projectile already tracks its original target across camera changes.
	for (const auto* arrow : m_vTARROW)
	{
		const auto id = arrow->m_vTSKILLDATA.m_wID;
		if (school(id, 0, 0) == School::None) continue;
		auto* caster = FindOBJ(arrow->m_dwHostID, arrow->m_bHostType);
		if (!isCaster(caster) || !caster->m_bSFX || caster->m_bGARBAGE || caster->m_bGMHide ||
			!CanCharacterSee(m_pMainChar, caster)) continue;
		const bool local = caster == m_pMainChar;
		const auto& p = arrow->m_vPosition;
		submit({school(id, 0, caster->m_bClassID), Phase::Flight,
			p._41, p._42, p._43, .46f, float(arrow->m_dwTick % 600) / 600.f,
			float(id), local ? .88f : .52f}, local);
	}
}
