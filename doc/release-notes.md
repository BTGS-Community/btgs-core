BTGS Core version 1.0.0 (draft)
=======================
Notable changes
---------------

- New chain: SHA-256d block hash, BTGS network magic, ports and address prefixes
- Block reward 12 BTGS, 1/14 less every 157,680 blocks; dev fund paid first
  (25% -> 5%), then 70% smartnodes, 30% miners; no treasury
- Smartnode collateral 20,000 BTGS; BTGS quorums for ChainLocks and InstantSend
- Programs and data folder: btgsd, btgs-qt, btgs-cli, btgs-wallet, btgs-tx; ~/.btgscore, btgscore.conf
- Includes the bug and denial-of-service fixes of Dash Core v24.0.6 (details in release-notes/); a smartnode that sets -maxmempool below 500 will not start, so remove that setting or raise it

Release notes of the Dash Core versions this release is based on are in
[doc/release-notes/](release-notes/).
