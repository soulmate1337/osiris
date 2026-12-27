using TMap.Data;
using TMap.Protocol;
using TMap.Server.Map;
using Xunit;

namespace TMap.Server.Tests;

/// <summary>
/// CS_FINISHSKILL_ACK — the packet that carries every ordinary player attack in this build. The key property
/// is equivalence: it is a new front door onto the same per-target hit as CS_DEFEND_REQ, so the same skill on
/// the same monster with the same RNG must land the same damage through either packet.
/// </summary>
public class FinishSkillTests
{
    private const byte OtPc = 1, OtMon = 2, TcontryN = 3;
    private const byte SdtAbility = 1, SaOnce = 0, SviDecrease = 2, SattPhysic = 1, MtypeHp = 14;
    private const ushort Sid = 200;

    private static SkillTemplate Whirlwind(byte chance = 100)
    {
        var skill = DrainSkill(418) with { HitInit = chance, HitInc = 10, ReuseDelay = 16000 };
        skill.Data.Clear();
        return skill;
    }

    [Fact]
    public async Task Whirlwind_PullsFiveNearestDistinctEnemies_OnceAtCasterPosition()
    {
        var mobs = Enumerable.Range(1, 6).Select(i => Mob((uint)(100 + i))).ToArray();
        for (int i = 0; i < mobs.Length; i++) mobs[i].PosX += i + 1;
        var (h, s, c) = await Setup(Whirlwind(), mobs);
        s.Char!.Hp = 100;
        var targets = mobs.Reverse().Select(m => (m.Id, OtMon)).Append((101u, OtMon)).ToArray();
        await h.Service.DispatchClientAsync(s, FinishSkill(1, 418, targets));
        Assert.Empty(c.WithId(Msg.CS_WARP_ACK));
        await h.Service.DispatchClientAsync(s, MapTestHarness.SkillUseReq(1, 418, x: 900, z: 900, targets: targets));
        await h.Service.DispatchClientAsync(s, FinishSkill(1, 418, targets));
        await h.Service.DispatchClientAsync(s, FinishSkill(1, 418, targets));
        var ids = c.WithId(Msg.CS_WARP_ACK).Select(bytes =>
        {
            var r = new PacketReader(bytes);
            uint id = r.ReadUInt32();
            Assert.Equal(OtMon, r.ReadByte());
            Assert.Equal(0u, r.ReadUInt32());
            Assert.Equal(100f, r.ReadFloat());
            Assert.Equal(0f, r.ReadFloat());
            Assert.Equal(100f, r.ReadFloat());
            return id;
        });
        Assert.Equal(new uint[] { 101, 102, 103, 104, 105 }, ids.Order());
    }

    [Fact]
    public async Task Whirlwind_RechecksRadiusAndExcludesImmuneAndFriendlyTargets()
    {
        var edge = Mob(101); edge.PosZ += 8;
        var moved = Mob(102);
        var immune = Mob(103); immune.ChartId = 30756;
        var ally = Mob(104, country: 0);
        var (h, s, c) = await Setup(Whirlwind(), edge, moved, immune, ally);
        s.Char!.Hp = 100;
        s.Char.Country = 0;
        s.Char.AidCountry = TcontryN;
        (uint, byte)[] targets = [(101, OtMon), (102, OtMon), (103, OtMon), (104, OtMon)];
        await h.Service.DispatchClientAsync(s, MapTestHarness.SkillUseReq(1, 418, targets: targets));
        moved.PosX += 8.1f;
        await h.Service.DispatchClientAsync(s, FinishSkill(1, 418, targets));
        Assert.Equal(101u, new PacketReader(Assert.Single(c.WithId(Msg.CS_WARP_ACK))).ReadUInt32());
    }

    private sealed class FixedRoll(int roll) : Random
    {
        public override int Next(int maxValue) => Math.Min(roll, maxValue - 1);
    }

    [Fact]
    public async Task Whirlwind_RejectsAnotherSenderAndExpiredOrRepeatedHits()
    {
        var (h, s, c) = await Setup(Whirlwind(), Mob(101));
        var (stranger, _) = await h.EnterAsync(2, 2, 2, x: 104, z: 100);
        s.Char!.Hp = 100;
        var cast = MapTestHarness.SkillUseReq(1, 418, targets: [(101, OtMon)]);
        var hit = FinishSkill(1, 418, (101, OtMon));
        await h.Service.DispatchClientAsync(stranger, cast);
        await h.Service.DispatchClientAsync(s, hit);
        Assert.Empty(c.WithId(Msg.CS_WARP_ACK));
        await h.Service.DispatchClientAsync(s, cast);
        Assert.NotNull(c.Last(Msg.CS_SKILLUSE_ACK));
        h.Service.NowMs += 3001;
        await h.Service.DispatchClientAsync(s, hit);
        Assert.Empty(c.WithId(Msg.CS_WARP_ACK));
    }

    [Theory]
    [InlineData(1, 69, 1)]
    [InlineData(1, 70, 0)]
    [InlineData(2, 70, 1)]
    public async Task Whirlwind_UsesChartChanceAndSendsOnlyToEnemyPlayer(byte level, int roll, int count)
    {
        var (h, s, c) = await Setup(Whirlwind(70));
        var (enemy, victim) = await h.EnterAsync(2, 2, 2, x: 104, z: 100);
        s.Char!.Hp = enemy.Char!.Hp = 100;
        s.Char.Skills.Single(k => k.SkillId == 418).Level = level;
        s.Char.Country = 0;
        enemy.Char.Country = 1;
        s.Char.AidCountry = enemy.Char.AidCountry = TcontryN;
        h.Service.CombatRng = new FixedRoll(roll);
        await h.Service.DispatchClientAsync(s, MapTestHarness.SkillUseReq(1, 418, targets: [(2, OtPc)]));
        await h.Service.DispatchClientAsync(s, FinishSkill(1, 418, (2, OtPc), (2, OtPc)));
        Assert.Equal(count, victim.WithId(Msg.CS_WARP_ACK).Count());
        Assert.Empty(c.WithId(Msg.CS_WARP_ACK));
    }

    // A deterministic skill: MTYPE_HP drain of 20 (no AP−DP roll), so damage is exact.
    private static SkillTemplate DrainSkill(ushort id = Sid, ushort mapId = 0xFFFF, byte positive = 0)
    {
        var t = new SkillTemplate(id, Kind: 0, UseMp: 0, UseMpType: 0, UseHp: 0, UseHpType: 0,
            StartLevel: 1, MaxLevel: 10, NextLevel: 1, ReuseDelay: 0, ReuseDelayInc: 0, LoopDelay: 0,
            KindDelay: 0, SpeedApply: 0, Positive: positive, MapId: mapId);
        t.Data.Add(new SkillDataRow(Action: SaOnce, Type: SdtAbility, Attr: SattPhysic, Exec: MtypeHp,
            Inc: SviDecrease, Value: 20, ValueInc: 0, Calc: 0));
        return t;
    }

    private static Monster Mob(uint id, byte country = TcontryN, uint hp = 100)
        => new()
        {
            Id = id, ChartId = 500, Level = 5, MaxHp = hp, Hp = hp, MaxMp = 100, Mp = 100,
            PosX = 100, PosZ = 100, Region = 7, Channel = 1, MapId = 0, Country = country,
        };

    private static async Task<(MapTestHarness h, ClientSession s, FakeClientChannel c)> Setup(
        SkillTemplate skill, params Monster[] mobs)
    {
        var store = new TemplateStore();
        store.Skills[skill.Id] = skill;
        // AidCountry = TCONTRY_N mirrors a live session (the world sends it in MW_ENTERCHAR).
        var ch = new Character { CharId = 1, Name = "Hero", Level = 10, AidCountry = TcontryN };
        ch.Skills.Add(new Skill { SkillId = skill.Id, Level = 1, Template = skill });
        var h = new MapTestHarness(store);
        var (s, c) = await h.EnterAsync(1, 1, 1, x: 100, z: 100, preSeeded: ch);
        foreach (var m in mobs) h.Service.SpawnMonster(m);
        h.Service.CombatRng = new Random(1);
        c.Clear();
        return (h, s, c);
    }

    /// <summary>CS_FINISHSKILL_ACK exactly as the client writes it (TClient CSSender.cpp:2996). IsLinked and IsFake
    /// are C++ BOOL = 4 bytes — if the server read them as 1 byte the target list would misparse and no hit land,
    /// so every damage assertion below also pins the wire width.</summary>
    private static byte[] FinishSkill(uint attackId, ushort skillId, params (uint id, byte type)[] targets)
    {
        var w = new PacketWriter(Msg.CS_FINISHSKILL_ACK);
        w.WriteUInt32(attackId);             // dwAttackID
        w.WriteUInt32(attackId);             // dwID
        w.WriteByte(OtPc);                   // bType
        w.WriteFloat(100); w.WriteFloat(0); w.WriteFloat(100);
        w.WriteUInt16(skillId);
        w.WriteUInt32(0);                    // IsLinked (BOOL)
        w.WriteUInt32(0);                    // IsFake   (BOOL)
        w.WriteUInt16(0);                    // wPartyID
        w.WriteByte((byte)targets.Length);
        foreach (var (id, type) in targets) { w.WriteUInt32(id); w.WriteByte(type); }
        return w.ToArray();
    }

    // ---- it lands ----

    [Fact]
    public async Task PlayerAttack_DamagesTheMonster()
    {
        var mon = Mob(0x30001);
        var (h, s, _) = await Setup(DrainSkill(), mon);

        await h.Service.DispatchClientAsync(s, FinishSkill(1, Sid, (mon.Id, OtMon)));

        Assert.Equal(80u, mon.Hp);
    }

    [Fact]
    public async Task PlayerAttack_BroadcastsTheHit()
    {
        var mon = Mob(0x30001);
        var (h, s, c) = await Setup(DrainSkill(), mon);

        await h.Service.DispatchClientAsync(s, FinishSkill(1, Sid, (mon.Id, OtMon)));

        Assert.True(c.Has(Msg.CS_DEFEND_ACK), "the attacker must see the hit result");
    }

    [Fact]
    public async Task SameDamageAsTheClassicDefendPath()
    {
        var viaFinish = Mob(0x30001);
        var (h1, s1, c1) = await Setup(DrainSkill(), viaFinish);
        await h1.Service.DispatchClientAsync(s1, FinishSkill(1, Sid, (viaFinish.Id, OtMon)));

        var viaDefend = Mob(0x30001);
        var (h2, s2, c2) = await Setup(DrainSkill(), viaDefend);
        await h2.Service.DispatchClientAsync(s2, MapTestHarness.DefendReq(1, viaDefend.Id, skillId: Sid, hostId: 1));   // a real client sends its own id as host

        Assert.Equal(viaDefend.Hp, viaFinish.Hp);
        // Two fields legitimately differ between the doors: dwActID/dwAniID (literal 0 on the FINISHSKILL path, per
        // the C++) and the six positions (CS_DEFEND_REQ carries the attacker's position, FINISHSKILL the ground
        // point). Blank exactly those; every other byte — hit type, attack-power band, levels, skill, and the
        // per-exec damage map — must be identical.
        Assert.Equal(Blank(c2.Last(Msg.CS_DEFEND_ACK)!), Blank(c1.Last(Msg.CS_DEFEND_ACK)!));
    }

    // CS_DEFEND_ACK body offsets (CombatCoreTests.DamageMap walks the same layout): ids+types+host = 15, then
    // dwActID(4) dwAniID(4) at 15..22; bIsMaintain..bPerform run 23..58; the six position floats are 59..82.
    private static byte[] Blank(byte[] ack)
    {
        var copy = (byte[])ack.Clone();
        Array.Clear(copy, PacketHeader.Size + 15, 8);    // dwActID, dwAniID
        Array.Clear(copy, PacketHeader.Size + 59, 24);   // atk X/Y/Z, def X/Y/Z
        return copy;
    }

    [Fact]
    public async Task EveryListedTargetIsHit()
    {
        var a = Mob(0x30001); var b = Mob(0x30002);
        var (h, s, _) = await Setup(DrainSkill(), a, b);

        await h.Service.DispatchClientAsync(s, FinishSkill(1, Sid, (a.Id, OtMon), (b.Id, OtMon)));

        Assert.Equal(80u, a.Hp);
        Assert.Equal(80u, b.Hp);
    }

    // ---- what it refuses ----

    [Fact]
    public async Task UnknownSkillTemplate_IsIgnored()
    {
        var mon = Mob(0x30001);
        var (h, s, _) = await Setup(DrainSkill(), mon);

        await h.Service.DispatchClientAsync(s, FinishSkill(1, 999, (mon.Id, OtMon)));

        Assert.Equal(100u, mon.Hp);
    }

    [Fact]
    public async Task AnotherPlayerCannotBeNamedAsTheAttacker()
    {
        var mon = Mob(0x30001);
        var (h, s, _) = await Setup(DrainSkill(), mon);

        await h.Service.DispatchClientAsync(s, FinishSkill(attackId: 42, Sid, (mon.Id, OtMon)));

        Assert.Equal(100u, mon.Hp);
    }

    [Fact]
    public async Task MapRestrictedSkill_OffItsMap_IsIgnored()
    {
        var mon = Mob(0x30001);
        var (h, s, _) = await Setup(DrainSkill(mapId: 550), mon);   // usable only on map 550; hero is on 0

        await h.Service.DispatchClientAsync(s, FinishSkill(1, Sid, (mon.Id, OtMon)));

        Assert.Equal(100u, mon.Hp);
    }

    [Fact]
    public async Task NegativeSkill_SkipsAMonsterOfTheAttackersOwnFaction()
    {
        var own = Mob(0x30001, country: 1);   // hero is country 1 (the enter packet's) — a same-faction guard
        var (h, s, _) = await Setup(DrainSkill(positive: 0), own);

        await h.Service.DispatchClientAsync(s, FinishSkill(1, Sid, (own.Id, OtMon)));

        Assert.Equal(100u, own.Hp);
    }
}
