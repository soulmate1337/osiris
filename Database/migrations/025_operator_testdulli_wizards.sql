-- 025_operator_testdulli_wizards
--
-- Makes the wizards (bClass 3, TCLASS_WIZARD) on the account of the operator TestDulli operators too (TOPERATORTABLE), to test
-- the effects of their spells. Found by the account, with the same spellings of the name as in 024. Deleted characters are left
-- out. The map server reads the table when it starts.
--
-- Idempotent: only inserts when absent. Without a wizard on that account it does nothing.
USE [TGame_gsp];
GO

INSERT INTO dbo.TOPERATORTABLE (dwOperatorID)
SELECT c.dwCharID
FROM dbo.TCHARTABLE c
WHERE c.bClass = 3
  AND c.bDelete = 0
  AND c.dwUserID IN (SELECT t.dwUserID FROM dbo.TCHARTABLE t
                     WHERE t.bDelete = 0 AND UPPER(LTRIM(RTRIM(t.szName))) LIKE 'TESTDU[LI1|][LI1|][LI1|]')
  AND NOT EXISTS (SELECT 1 FROM dbo.TOPERATORTABLE o WHERE o.dwOperatorID = c.dwCharID);
PRINT CONCAT('Operators added: ', @@ROWCOUNT);
GO
