-- 023_operator_testdulli
--
-- Makes the character TestDulli an operator (TOPERATORTABLE): it may move anywhere (Ctrl + click on the world map), next to a player,
-- give gifts, ban chat, and give itself money (!gold n / !silver n in the chat). The map server reads the table when it starts.
--
-- Idempotent: only inserts when absent. Without such a character it does nothing.
USE [TGame_gsp];
GO

INSERT INTO dbo.TOPERATORTABLE (dwOperatorID)
SELECT c.dwCharID
FROM dbo.TCHARTABLE c
WHERE c.szName = 'TestDulli'
  AND NOT EXISTS (SELECT 1 FROM dbo.TOPERATORTABLE o WHERE o.dwOperatorID = c.dwCharID);
PRINT CONCAT('Operators added: ', @@ROWCOUNT);
GO
