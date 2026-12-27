using TMap.Data;
using TMap.Protocol;

namespace TMap.Server.Map;

// Only the targets announced by a paid cast may resolve a hit, once each.
internal sealed record WhirlwindCast(uint Tick, ushort Map, byte Channel, HashSet<(uint, byte)> Remaining);

public sealed partial class MapService
{
    private const ushort CaptivatingWhirlwind = 418;
    private const float WhirlwindRadius = 8f; // TSkill.tcd, m_fAtkRange (MCIRCLE)

    private (uint, byte)[] BeginWhirlwind(ClientSession s, Character ch, (uint, byte)[] targets)
    {
        var selected = targets.Distinct()
            .Select(t => (Target: t, Distance: WhirlwindDistance(s, ch, t.Item1, t.Item2)))
            .Where(t => t.Distance <= WhirlwindRadius * WhirlwindRadius)
            .OrderBy(t => t.Distance).Take(5).Select(t => t.Target).ToArray();
        s.Whirlwind = new(NowMs, ch.MapId, s.Channel, selected.ToHashSet());
        return selected;
    }

    private float WhirlwindDistance(ClientSession s, Character ch, uint id, byte type)
    {
        float x, y, z;
        if (type == Monster.OtMon && _state.FindMonster(id) is { Dead: false, Hp: > 0 } m
            && m.Channel == s.Channel && m.MapId == ch.MapId && m.ChartId is not (>= 30756 and <= 30768)
            && (m.Country == TcontryN || (WarCountryOf(ch) != TcontryB && m.Country != WarCountryOf(ch))))
            (x, y, z) = (m.PosX, m.PosY, m.PosZ);
        else if (type == OtPc && id != ch.CharId &&
            _state.FindByChar(id) is { State: EnterState.InGame, Char: { Hp: > 0 } other } ts &&
            ts.Channel == s.Channel && other.MapId == ch.MapId && !ArenaApart(ch, other) && !InPeaceTerritory(other) &&
            (CanFight(other, ch) || (ch.DuelId != 0 && ch.DuelTarget == id && other.DuelTarget == ch.CharId &&
                ch.DuelType is not (DuelEnd or DuelStandby))))
            (x, y, z) = (other.PosX, other.PosY, other.PosZ);
        else return float.PositiveInfinity;

        float dx = x - ch.PosX, dz = z - ch.PosZ;
        return Math.Abs(y - ch.PosY) <= WhirlwindRadius ? dx * dx + dz * dz : float.PositiveInfinity;
    }

    private bool ConsumeWhirlwindTarget(ClientSession s, Character ch, uint id, byte type)
        => s.Whirlwind is { } cast && unchecked(NowMs - cast.Tick) <= 3000 &&
           cast.Map == ch.MapId && cast.Channel == s.Channel && cast.Remaining.Remove((id, type)) &&
           ch.Hp > 0 && !CheckPeaceZone(ch) && WhirlwindDistance(s, ch, id, type) <= WhirlwindRadius * WhirlwindRadius;

    // The skill's own per-rank accuracy replaces the generic attack roll (CTObjBase::GetAtkHitType).
    private byte WhirlwindHit(SkillTemplate skill, byte level)
        => CombatRng.Next(100) < skill.HitInit + (level - 1) * skill.HitInc ? HtNormal : HtMiss;

    // The victim (or monster host) checks gate collision, then reports its new position via MOVE/MONMOVE.
    private static void PullToCaster(ClientSession? host, Character caster, uint id, byte type)
    {
        if (host is not { State: EnterState.InGame }) return;
        var w = new PacketWriter(Msg.CS_WARP_ACK);
        w.WriteUInt32(id);
        w.WriteByte(type);
        w.WriteUInt32(0); // no random scatter
        w.WriteFloat(caster.PosX); w.WriteFloat(caster.PosY); w.WriteFloat(caster.PosZ);
        host.Send(w.ToArray());
    }
}
