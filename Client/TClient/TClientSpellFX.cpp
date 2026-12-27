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
		e.floor = obj->m_fSizeY * .64f;
		e.x = obj->GetPositionX() - .45f * sinf(angle);
		e.y = obj->GetPositionY() + e.floor;
		e.z = obj->GetPositionZ() - .45f * cosf(angle);
	}
}

bool CTClientGame::AddSpellPulse(CTClientObjBase* caster, LPTSKILL skill, SpellFX::Phase phase,
	CTClientObjBase* target, const D3DXVECTOR3* ground)
{
	using namespace SpellFX;
	if (!isCaster(caster) || !skill) return false;
	const School element = school(skill->m_wSkillID, skill->m_bKind, caster->m_bClassID);
	if (element == School::None) return false;

	// "Ice Rain" (424) puts an invisible object on the ground that uses 425 every second: that one makes the rain.
	const WORD id = skill->m_wSkillID;
	if ((id == 424 && phase == Phase::Ground) || (id == iceRainTick && phase == Phase::Release)) return false;
	if (id == iceRainTick && phase == Phase::Ground) phase = Phase::Rain;

	// "Pillar of Lava" breaks out of the ground under its target, painted fire without smoke.
	const bool lava = id == 407;
	if (lava && phase == Phase::Impact) phase = Phase::Eruption;
	if (id == whirlwindSkill && phase == Phase::Release) return false;

	const bool local = caster == m_pMainChar;
	auto* anchor = target ? target : caster;
	if (!anchor->m_bSFX || anchor->m_bGARBAGE || anchor->m_bGMHide ||
		(anchor != m_pMainChar && !CanDetect(m_pMainChar, anchor))) return false;

	const Look size = look(phase, element, anchor->m_fSizeY, skill->m_fAtkRange);
	DWORD duration = size.duration;
	const auto pos = ground ? *ground : anchor->GetPosition();
	Event e = {element, phase, pos.x, pos.y, pos.z, size.radius, 0.f,
		float((id * 37u + caster->m_dwID * 13u + m_vKEY.m_dwTick / 7u) % 251u), size.strength * (local || phase == Phase::Rain ? 1.f : .65f)};
	e.painted = lava;
	e.skillID = id;
	switch (phase)
	{
	case Phase::Charge:
		duration = local ? m_dwMaxChargeTick : skill->m_dwSpellTick;
		if (!duration || !skill->m_dwSpellTick) return false;
		break;
	case Phase::Release:
		atHands(e, caster);
		break;
	case Phase::Ground:
		if (id == whirlwindSkill && skill->m_fAtkRange > 0.f)
			e.radius = skill->m_fAtkRange;
		break;
	case Phase::Rain:
	case Phase::Eruption:
		break;
	case Phase::Impact:
		// Area hits and periodic effects should not flood a group with full-size pulses.
		if (skill->m_fAtkRange > 0.f || (!skill->m_bKind && skill->m_wSkillID != 34))
			e.strength *= .7f;
		break;
	default: return false;
	}
	if (skill->m_wSkillID == 34) e.strength *= .8f;

	// One charge per actor. Repeated acknowledgements never keep a cancelled charge alive.
	if (phase == Phase::Charge || phase == Phase::Release)
	{
		for (auto& pulse : m_spellPulses)
			if (pulse.event.phase == Phase::Charge && pulse.casterID == caster->m_dwID &&
				pulse.casterType == caster->m_bType)
				pulse.duration = 0;
	}
	// End the seal at release without igniting a second burst on the caster.
	if (lava && phase == Phase::Release) return false;
	if (lava && phase == Phase::Charge)
	{
		// Use the very same TSFX as Enhanced Fire Chakra, scoped to the cast
		// so cancelling the action clears it without touching equipped auras.
		const auto* chakra = CTChart::FindTITEMTEMP(25011);
		const auto count = caster->m_vTACTIONSFX.size();
		if (chakra && chakra->m_wUseValue)
			caster->PlayTActionSFX(&caster->m_vTACTIONSFX, chakra->m_wUseValue, TRUE, 0xFFFF030E);
		if (caster->m_vTACTIONSFX.size() > count) return true;
		// Older item charts can still use the projected rune below.
	}
	if (m_spellPulses.size() >= 64)
	{
		auto it = m_spellPulses.begin();
		while (it != m_spellPulses.end() && it->local) ++it;
		if (it == m_spellPulses.end() && !local) return false;
		m_spellPulses.erase(it == m_spellPulses.end() ? m_spellPulses.begin() : it);
	}
	m_spellPulses.push_back({e, m_vKEY.m_dwTick, duration, caster->m_dwID, caster->m_bType,
		skill->m_bActionID[TSKILLACTION_SPELL], local});
	// "Ice Storm" (416) hails on its target.
	if (id == 416 && phase == Phase::Impact)
	{
		const Look hail = look(Phase::Rain, element, 0.f, 0.f);
		e.phase = Phase::Rain;
		e.radius = 3.2f;
		e.strength = hail.strength;
		m_spellPulses.push_back({e, m_vKEY.m_dwTick, hail.duration, caster->m_dwID, caster->m_bType, 0, local});
	}
	if (phase == Phase::Eruption && (local || anchor == m_pMainChar) && CTNationOption::CAMERA_QUAKE && shown())
	{
		DoQUAKE(TQUAKE_DEFEND);
		m_dwQUAKETick = 320;
	}
	return SpellFX::shown();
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
		const float priority = e.phase == Phase::Impact ? 0.f : e.phase == Phase::Rain ? 5500.f : e.phase == Phase::Eruption ? 3000.f : 1000.f;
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
			if (e.painted)
			{
				// Centre the seal on the moving caster, independent of facing.
				e.x = obj->GetPositionX();
				e.y = obj->GetPositionY();
				e.z = obj->GetPositionZ();
			}
			else atHands(e, obj);
		}
		if (age >= pulse.duration) continue;
		e.progress = float(age) / float(pulse.duration);
		e.seconds = float(pulse.duration) * .001f;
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
		const School element = school(id, 0, caster->m_bClassID);
		const Look size = look(Phase::Flight, element, 0.f, 0.f);
		Event e = {element, Phase::Flight,
			p._41, p._42, p._43, size.radius, float(arrow->m_dwTick % 600) / 600.f,
			float(id), size.strength * (local ? 1.f : .6f), .6f, 0.f, -p._31, -p._32, -p._33};
		e.painted = id == 407;
		e.skillID = id;
		submit(e, local);
	}
}
