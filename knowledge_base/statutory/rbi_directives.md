# Reserve Bank of India (RBI) Directives — Master Compliance Index

See primary document: [rbi_payment_directives.md](./rbi_payment_directives.md)

## Summary of Directives Covered:
1. **Master Direction on Digital Payment Security Controls** (RBI/2020-21/74 dated February 18, 2021)
   - Application Security Life Cycle (ASLC) validation (SAST/DAST, independent VAPT)
   - Dynamic Additional Factor of Authentication (AFA) bound to amount and payee
   - Continuous real-time fraud monitoring (velocity, geo, device fingerprint, IP reputation)
   - Session timeouts (5-minute inactivity limit) and one-device-one-account restrictions

2. **Card-on-File Tokenisation (CoFT)** (Circulars DPSS.CO.PD No.1463/02.14.003/2018-19 and CO.DPSS.POLC.No.S-516/02-14-003/2021-22)
   - Absolute statutory ban on merchant and aggregator storage of raw PAN, CVV, expiry date, PIN
   - Authorized Token Service Provider (TSP) architecture with card networks and issuers
   - Merchants permitted to store only: Token, Token Reference Number, and truncated PAN (last 4 digits)

3. **Storage of Payment System Data (Data Localization Directive)** (RBI/2017-18/153 DPSS.CO.OD No. 2785/06.08.005/2017-2018 dated April 6, 2018)
   - 100% domestic data storage within Indian territory for all payment transaction data, credentials, and audit logs
   - Strict 24-hour return-and-purge rule for overseas processing of cross-border transactions
   - Annual System Audit Report (SAR) by CERT-In empanelled cybersecurity auditors

Please refer to [rbi_payment_directives.md](./rbi_payment_directives.md) for the complete, full-text statutory specification and pure C implementation architecture.
