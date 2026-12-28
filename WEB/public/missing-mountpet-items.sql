-- 006_titemchart_missing_mountpet_items
--
-- Adds the 1 mount/pet item(s) present in the client data (Game/Tcd/TItem.tcd)
-- but missing from dbo.TITEMCHART. TITEMCHART has 52 NOT-NULL columns and ~15 of them
-- do not exist in the client file, so each row is built by CLONING an existing sibling
-- of the same item type (bType) and overwriting the fields the client file provides
-- (same technique as 004_companion_missing_species.sql on TMONSTERCHART).
--
-- Inherited from the sibling (not present in TItem.tcd): fPrice, fPvPrice, bIsSell,
-- bEquipSkill, bUseItemKind/Count, bGrade, bDropLevel, dwSpeedInc, bItemCountry,
-- fRevision/fMRevision/fAtRate/fMAtRate, wItemProb_G, wWeight, bGroupID, bInitState, wExpandValue.
--
-- NOTE: TMapSvr/TWorldSvr load TITEMCHART once at startup - RESTART the servers after applying.
-- Idempotent: each insert is guarded by IF NOT EXISTS (target) AND EXISTS (sibling).
USE [TGame_gsp];
GO

SET NOCOUNT ON;
GO

-- 20015  Sky Behemoth (Mesh Item)  (clone of 18532, bType=12)
IF NOT EXISTS (SELECT 1 FROM dbo.TITEMCHART WHERE wItemID = 20015)
   AND EXISTS (SELECT 1 FROM dbo.TITEMCHART WHERE wItemID = 18532)
BEGIN
    SELECT * INTO #t20015 FROM dbo.TITEMCHART WHERE wItemID = 18532;
    UPDATE #t20015 SET wItemID=20015, szNAME=N'Sky Behemoth (Mesh Item)', bType=12, bKind=23, wAttrID=0, wUseValue=46, dwSlotID=0, dwClassID=63, bPrmSlotID=255, bSubSlotID=255, bLevel=1, bCanRepair=0, dwDuraMax=0, bRefineMax=0, bMinRange=0, bMaxRange=0, bStack=250, bSlotCount=0, bCanGamble=0, bGambleProb=0, bDestroyProb=0, bCanGrade=0, bCanMagic=0, bCanRare=0, wDelayGroupID=0, dwDelay=0, bIsSpecial=1, wUseTime=0, bUseType=66, bCanWrap=0, dwCode=1048783, bCanColor=0;
    INSERT INTO dbo.TITEMCHART SELECT * FROM #t20015;
    DROP TABLE #t20015;
END
GO
