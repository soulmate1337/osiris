-- 024_operator_testdulli_spelling
--
-- 023 named the character TestDulli as read from the screen, where a small L and a capital i look the same, and did not find it.
-- This takes every spelling of that name: L, i, 1 or | in the three places, in any case.
--
-- Idempotent: only inserts when absent.
USE [TGame_gsp];
GO

INSERT INTO dbo.TOPERATORTABLE (dwOperatorID)
SELECT c.dwCharID
FROM dbo.TCHARTABLE c
WHERE UPPER(LTRIM(RTRIM(c.szName))) LIKE 'TESTDU[LI1|][LI1|][LI1|]'
  AND NOT EXISTS (SELECT 1 FROM dbo.TOPERATORTABLE o WHERE o.dwOperatorID = c.dwCharID);
PRINT CONCAT('Operators added: ', @@ROWCOUNT);
GO
