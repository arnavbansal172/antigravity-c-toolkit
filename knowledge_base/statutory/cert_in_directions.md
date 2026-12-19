# CERT-In Cybersecurity Directions (April 28, 2022)

## Statutory Authority & Legal Foundation
- **Legal Authority**: Section 70B, sub-section (6) of the Information Technology Act, 2000 (IT Act 2000).
- **Executive Order**: Directions under sub-section (6) of Section 70B of the Information Technology Act, 2000 relating to information security practices, procedure, prevention, response and reporting of cyber incidents for Safe & Trusted Internet.
- **Reference Number**: Order No. 20(3)/2022-CERT-In.
- **Issuing Date**: April 28, 2022 (Effective June 27, 2022 / September 25, 2022 for MSMEs).
- **Issuing Agency**: Indian Computer Emergency Response Team (CERT-In), Ministry of Electronics and Information Technology (MeitY), Government of India.
- **Penal Consequence**: Non-compliance invokes Section 70B(7) of the Information Technology Act, 2000, punishable with imprisonment for a term up to one year, or with fine up to one lakh rupees, or with both.

---

## 1. Executive Summary of Mandatory Directives

The directions impose six legally binding cyber defense mandates on all service providers, intermediaries, data centres, body corporate, and government organisations operating within the territory of India:

```
+-------------------------------------------------------------------------------------------------+
|                                CERT-IN 2022 CORE MANDATE SUMMARY                                |
+-------------------------------------------------------------------------------------------------+
| Mandate 1 | Precise Stratum-1 Clock Synchronization (NPL & NIC NTP Traceability)                |
| Mandate 2 | Mandatory 6-Hour Incident Reporting Window Across 20 Identified Incident Types      |
| Mandate 3 | Mandatory 180-Day Rolling ICT System Log Retention Within Indian Jurisdiction        |
| Mandate 4 | 5-Year Subscriber/Customer Record Retention (VPN, Cloud, Data Centres, Crypto)      |
| Mandate 5 | Mandatory Designation & Registration of 24x7 Point of Contact (PoC) with CERT-In   |
| Mandate 6 | Mandatory Compliance with Cyber Security Directions Issued in Writing by CERT-In    |
+-------------------------------------------------------------------------------------------------+
```

---

## 2. Mandate 1: Precise Stratum-1 Clock Synchronization

### 2.1 Legal Specification
All service providers, intermediaries, data centres, body corporate, and government organisations must synchronize their ICT system clocks with:
1. The Network Time Protocol (NTP) servers of the **National Physical Laboratory (NPL)**, CSIR, New Delhi.
2. The Network Time Protocol (NTP) servers of the **National Informatics Centre (NIC)**.
3. NTP servers traceable to NPL or NIC.

### 2.2 Authorized NTP Server Endpoints
- **NPL India Primary**: `time.nplindia.org` (Stratum 1, traceable to Indian Standard Time [IST] / UTC(NPLI)).
- **NIC India Primary**: `time.nic.in` / `samay1.nic.in`, `samay2.nic.in` (Stratum 1, traceable to national primary standard).
- **Alternative Traceable Sources**: GPS-based master clocks located inside Indian territory disciplined to UTC(NPLI).

### 2.3 Technical Requirements for Systems C Implementations
- System clocks must maintain microsecond resolution.
- Clock drift must not exceed $\pm 5\,\text{milliseconds}$ relative to stratum-1 reference.
- System daemons logging security events must query NTP reference via RFC 5905 client protocol and record timestamps in ISO 8601 / RFC 3339 format with explicit millisecond/microsecond offset:
  `YYYY-MM-DDTHH:MM:SS.ffffff+05:30`.
- System logs must never use local unsynchronized RTC time without UTC/IST discipline.

---

## 3. Mandate 2: Mandatory 6-Hour Incident Reporting Window

### 3.1 Statutory Timeline
Any cyber incident must be formally reported to CERT-In **within 6 hours** of noticing the incident or being brought to notice of such incident.

### 3.2 Dispatch Channels to CERT-In
- **Email**: `incident@cert-in.org.in`
- **Toll-Free Telephone**: `1800-11-4949`
- **Fax**: `1800-11-6969`
- **Online Incident Reporting Portal**: `https://www.cert-in.org.in`

### 3.3 Mandatory Incident Reporting Schema
Reports submitted to CERT-In must contain:
1. Time of occurrence and time of detection of the incident (synchronized to IST).
2. Incident Category (one or more of the 20 statutory types).
3. Criticality / Severity assessment (Low, Medium, High, Critical).
4. Affected ICT systems, IP addresses, domains, and architecture tier.
5. Technical description of the incident, attack vector, and Indicators of Compromise (IoCs).
6. Root cause analysis (preliminary or confirmed).
7. Impact assessment (business interruption, data leakage, service impairment).
8. Remediation and mitigation measures implemented.
9. Contact details of the designated 24x7 Point of Contact (PoC).

---

## 4. Annexure I: Exhaustive Enumeration of 20 Incident Types

Any of the following 20 incident types triggers the mandatory 6-hour reporting requirement:

1. **Targeted scanning/probing of critical networks/systems**: Systematic port scanning, vulnerability fuzzing, or banner grabbing directed against sovereign, banking, energy, or critical enterprise infrastructure.
2. **Compromise of critical systems/information**: Unauthorized root/administrator access or exploitation of servers holding confidential, financial, or state data.
3. **Unauthorized access of IT systems/data**: Any bypass of authentication or privilege escalation granting illicit read/write access.
4. **Defacement of website or intrusion into a website and unauthorized changes**: Alteration of web presentation, unauthorized file uploads, or tampering with public portal contents.
5. **Malicious code attacks**: Infection or distribution of viruses, worms, Trojans, botnets, spyware, ransomware, or cryptocurrency miners within ICT systems.
6. **Attack on servers and network devices**: Exploitation or volumetric attacks directed against Database servers, Mail servers, Domain Name System (DNS) servers, or core routers and switches.
7. **Identity theft, spoofing, and phishing attacks**: Brand impersonation, spear phishing campaigns, credential harvesting portals, or ARP/DNS spoofing in production environments.
8. **Denial of Service (DoS) and Distributed Denial of Service (DDoS) attacks**: Volumetric SYN floods, UDP amplification, or application-layer HTTP floods degrading service availability.
9. **Attacks on Critical Information Infrastructure (CII), SCADA, and operational technology**: Exploitation or tampering with industrial control systems, telemetry, or supervisory control systems.
10. **Attacks on applications**: Zero-day or known exploits targeting e-Governance applications, e-Commerce platforms, payment gateways, or enterprise web services.
11. **Data breach**: Unauthorized exfiltration, exposure, or leakage of sensitive business data, source code, or proprietary information.
12. **Data leak**: Accidental or misconfigured public exposure of internal databases, cloud buckets, or confidential datasets.
13. **Attacks on Internet of Things (IoT) devices and associated systems**: Compromise or weaponization of smart meters, sensors, cameras, or embedded controllers.
14. **Attacks or incidents affecting Digital Payment systems**: Exploitation of UPI switches, ATM switches, core banking interfaces, payment aggregator engines, or POS terminals.
15. **Attacks through malicious mobile apps**: Compromise of user endpoints or enterprise systems via Trojanized mobile applications.
16. **Fake mobile apps**: Discovery of deceptive or counterfeit applications impersonating the organization's official digital services on third-party stores or web channels.
17. **Unauthorized access to social media accounts**: Takeover or hijacked administration of corporate or sovereign public communication channels.
18. **Attacks or malicious activities affecting cloud computing systems/services**: Breaches targeting multi-tenant cloud control planes, container escapes, IAM compromises, or S3 bucket exposures.
19. **Attacks or malicious activities affecting systems in Artificial Intelligence (AI) and Machine Learning (ML)**: Adversarial attacks, model poisoning, model theft, prompt injection on critical automated decision engines, or data training pipeline corruption.
20. **High or critical rank vulnerabilities in software products/applications**: Discovery or disclosure of Common Vulnerabilities and Exposures (CVE) rated High or Critical (CVSS $\ge 7.0$) in production software stacks.

---

## 5. Mandate 3: 180-Day Rolling ICT Audit Log Retention

### 5.1 Retention Period and Sovereign Territorial Constraint
All ICT logs must be securely maintained for a **rolling period of 180 days strictly within the Indian jurisdiction**. Moving logs to foreign data centers, overseas cloud buckets, or jurisdictions outside India is a direct statutory violation.

### 5.2 Mandatory Log Categories
Systems must capture and retain:
1. **Network Logs**: Ingress/egress firewall traffic, edge router NetFlow/IPFIX, proxy logs, NAT translation tables, and VPN connection logs.
2. **DNS Logs**: Authoritative and recursive DNS query/response logs containing client IP, requested domain, and resolved records.
3. **Authentication Logs**: PAM events, SSH session records, Active Directory/LDAP logs, Kerberos tickets, MFA verification logs, failed password attempts, and sudo/su elevation records.
4. **Host & Kernel Logs**: Linux `auditd` syscall events (execve, open, ptrace), `syslog`/`journald`, kernel ring buffer (`dmesg`), and package manager alteration records.
5. **Application & Database Logs**: Web server access and error logs (Nginx/Apache), SQL execution logs, API gateway request envelopes, and transaction state logs.

### 5.3 Cryptographic Integrity and Immutability Requirements
- Logs must be written to append-only volumes or Write-Once-Read-Many (WORM) storage.
- Log chunks must be periodically hashed (SHA-256) and signed with HMAC or private keys to ensure non-repudiation during legal evidentiary submission under Section 65B of the Indian Evidence Act, 1872 / Bharatiya Sakshya Adhiniyam, 2023.

---

## 6. Mandate 4: 5-Year Subscriber Data Retention

Data Centres, Virtual Private Server (VPS) providers, Cloud Service Providers (CSPs), and Virtual Private Network (VPN) service providers must register and maintain the following verified subscriber details for **5 years** after cancellation or withdrawal of registration:
1. Validated names of subscribers/customers hiring the services.
2. Period of hire including specified start and end dates.
3. IPs allotted to / being used by the members.
4. Email address and IP address alongside timestamp used at time of registration.
5. Purpose for hiring the services.
6. Validated address and contact numbers.
7. Ownership pattern of the client entity.

---

## 7. Systems C Telemetry & Compliance Architecture

```
+-------------------------------------------------------------------------------------------------+
|                         CERT-IN DIRECTIONS SYSTEMS C ARCHITECTURE                                |
+-------------------------------------------------------------------------------------------------+
| 1. NTP Sync Daemon         | Disciplines local monotonic clock to time.nplindia.org via UDP 123 |
| 2. RFC 5424 Syslog Emitter | Pure C zero-heap structured syslog formatter with microsecond IST  |
| 3. Tamper-Resistant Journal| Rolling 180-day journal with SHA-256 block hashing on local NVMe    |
| 4. Incident Classifier     | Maps POSIX errors and security traps directly to 20 CERT-In types  |
| 5. 6-Hour Dispatch Hook    | Emergency FIFO queue alerting operations on high-rank CVE / breach |
+-------------------------------------------------------------------------------------------------+
```

### Systems C Implementation Specifications:
- **Zero-Allocation Syslog**: The telemetry module formats RFC 5424 syslog packets in a pre-allocated stack/arena buffer, incorporating enterprise structured data:
  `[certIn@58585 category="11" impact="critical" ntpSynced="true"]`.
- **Atomic Log Compaction**: Rotating 180-day logs compresses older chunks (`.gz`) using atomic write-rename to guarantee no log loss during abrupt power termination on battery-less hardware.
- **Fail-Safe Alerting**: If any process detects memory corruption (CWE-787) or network compromise, an immediate alert record is logged with category code 20 or 2, initiating the 6-hour incident triage workflow.
