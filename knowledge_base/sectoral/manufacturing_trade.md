# Indian Manufacturing, Sectoral Trade & Electronics Standards

## Statutory & Institutional Authority
This module codifies the regulatory architectures, operational schemes, customs messaging protocols, and product compliance standards governing Indian manufacturing, foreign trade, textiles, and electronics sectors:
- **Ministry of Textiles**: PM MITRA, PLI for Textiles, SAMARTH, and Texprocil export standards.
- **Directorate General of Foreign Trade (DGFT)** & **Central Board of Indirect Taxes and Customs (CBIC)**: Foreign Trade Policy 2023 (FTP 2023), ICEGATE Customs EDI messaging, and 8-digit ITC-HS classification.
- **Ministry of Electronics and Information Technology (MeitY)**: SPECS, PLI for Electronics, and Bureau of Indian Standards (BIS) Compulsory Registration Scheme (CRS).

---

## 1. Ministry of Textiles Schemes & Global Quality Compliance

### 1.1 PM Mega Integrated Textile Region and Apparel (PM MITRA)
- **Primary Citation**: Ministry of Textiles Notification No. 12/2/2021-P&G dated October 21, 2021.
- **The 5F Vision**: Farm to Fibre, Fibre to Factory, Factory to Fashion, Fashion to Foreign.
- **Park Locations**: 7 greenfield/brownfield mega parks established across 7 states: Virudhunagar (Tamil Nadu), Warangal (Telangana), Navsari (Gujarat), Kalaburagi (Karnataka), Dhar (Madhya Pradesh), Lucknow (Uttar Pradesh), and Amravati (Maharashtra).
- **Core Infrastructure**:
  - Minimum contiguous land area of 1,000 acres per park.
  - Common Effluent Treatment Plants (CETP) with Zero Liquid Discharge (ZLD) technologies.
  - Plug-and-play factory sheds, continuous uninterrupted green power supply, and integrated testing laboratories.
- **Financial Support**: Development Capital Support (DCS) up to ₹500 Crore per greenfield park and Competitive Incentive Support (CIS) up to ₹300 Crore per park to incentivize early tenant manufacturing units.

### 1.2 Production Linked Incentive (PLI) for Textiles
- **Primary Citation**: Notification No. 12/3/2021-P&G dated September 24, 2021.
- **Financial Outlay**: **₹10,683 Crore** targeting Man-Made Fibre (MMF) apparel, MMF fabrics, and Technical Textiles.
- **Two Investment Schemes**:
  - *Scheme Part 1*: Minimum investment in plant/machinery of **₹300 Crore**; minimum turnover of **₹600 Crore** required in Year 1. Incentive scale: 15% to 11% on incremental turnover over 5 years.
  - *Scheme Part 2*: Minimum investment of **₹100 Crore**; minimum turnover of **₹200 Crore** in Year 1. Incentive scale: 11% to 7% on incremental turnover over 5 years.

### 1.3 SAMARTH (Scheme for Capacity Building in Textile Sector)
- **Statutory Alignment**: National Skills Qualifications Framework (NSQF) compliant courses.
- **Governance Controls**:
  - 100% Aadhaar-Enabled Biometric Attendance System (AEBAS) for trainees and certified trainers.
  - CCTV surveillance in all training center classrooms and practical labs with live web feeds to the central monitoring server.
  - Wage employment placement tracking with minimum 70% placement requirement verified through EPFO / bank transfer records.

### 1.4 Texprocil & Global Sustainability Certifications
- **RCMC (Registration-Cum-Membership Certificate)**: Issued by Cotton Textiles Export Promotion Council (Texprocil) under FTP 2023 for export duty remissions (RoDTEP/RoSCTL).
- **Mandatory Global Certifications for Exporters**:
  - **OEKO-TEX Standard 100**: Testing for harmful substances, forbidden azo dyes, formaldehyde, and heavy metals.
  - **Global Organic Textile Standard (GOTS)**: Environmental and social criteria across the entire organic textile supply chain.
  - **ZDHC (Zero Discharge of Hazardous Chemicals)**: Conformance with Manufacturing Restricted Substances List (MRSL).

---

## 2. Foreign Trade (DGFT) & ICEGATE Customs EDI Messaging

### 2.1 Importer-Exporter Code (IEC)
- **Primary Source**: Foreign Trade Policy 2023 (FTP 2023), Directorate General of Foreign Trade (DGFT).
- **Format**: 10-character alphanumeric string, exactly identical to the entity’s Permanent Account Number (PAN).
- **Annual Maintenance**: Mandatory online updating/confirmation of IEC details on `dgft.gov.in` annually between **April 1 and June 30**; failing to do so causes immediate automated deactivation of the IEC.

### 2.2 ICEGATE Customs EDI Flat-File Messaging Protocol
- **Portal**: Indian Customs Electronic Gateway (`icegate.gov.in`), Central Board of Indirect Taxes and Customs (CBIC).
- **Message Types**:
  - *Bill of Entry (BE)*: Mandatory electronic filing for imported cargo customs clearance (Regular, In-Bond, Ex-Bond).
  - *Shipping Bill (SB)*: Mandatory electronic filing for export goods clearance (DTA, EOU, SEZ).
- **EDI Envelope Structure**:
  Customs messages follow structured flat-file ASCII formats delimited by delimiters (`~` or `\x1D`), grouped into tables and signed with a Class 3 Digital Signature Certificate (DSC):
  ```
  <TABLE>MESSAGE_HEADER
  <RECORD>ICEGATE~RES~BE_REGULAR~1.2~20231101~143000~MSG0001
  <TABLE>BE_HEADER
  <RECORD>27ABCDE1234F1Z5~0101010101~INBOM4~BE0012345~20231101~INR~1500000.00
  <TABLE>BE_ITEMS
  <RECORD>1~84713010~LAPTOP COMPUTERS~10~PCS~150000.00~1500000.00~0.00~18.00
  <TABLE>MESSAGE_TRAILER
  <RECORD>MSG0001~3~CHECKSUM_SHA256
  ```
- **Cryptographic Signing**: Every message envelope must be wrapped with a CMS/PKCS#7 cryptographic signature generated using the customs broker’s or importer’s Class 3 hardware token.

### 2.3 Indian Trade Classification (ITC-HS Codes)
India enforces an **8-digit Harmonized System (HS) code classification** based on the World Customs Organization (WCO) nomenclature:
```
  8 4 . 7 1 . 3 0 . 1 0
  ──┬── ──┬── ──┬── ──┬──
    │     │     │     └─ Digits 7-8: National Tariff Item (10 = Laptop / Notebook computers)
    │     │     └─────── Digits 5-6: WCO Subheading (30 = Portable automatic data processing)
    │     └───────────── Digits 3-4: Heading (71 = Automatic data processing machines)
    └─────────────────── Digits 1-2: Chapter (84 = Machinery, mechanical appliances, computers)
```
- Customs duty assessment, Integrated GST (IGST), Anti-Dumping Duty (ADD), and RoDTEP export remission rates are strictly determined by the 8-digit tariff code.

---

## 3. MeitY Electronics Schemes & BIS CRS Safety Standards

### 3.1 Scheme for Promotion of Manufacturing of Electronic Components and Semiconductors (SPECS)
- **Primary Source**: MeitY Gazette Notification No. W-38/15/2020-IPHW dated April 1, 2020.
- **Incentive**: **25% financial incentive** on capital expenditure for plant, machinery, equipment, cleanrooms, and associated utilities.
- **Target Segments**: Semiconductor wafer fabrication, display panels, assembly-testing-marking-packaging (ATMP), OSAT, multi-layer PCBs, SMD passive components, and camera modules.
- **Minimum Investment Thresholds**: Ranging from ₹5 Crore (passives) to ₹1,000 Crore (semiconductor fabs) over a 5-year investment window.

### 3.2 PLI for Large Scale Electronics Manufacturing
- **Primary Citation**: Gazette Notification No. W-38/14/2020-IPHW.
- **Incentive**: **4% to 6%** on incremental sales (over base year FY 2019-20) of manufactured mobile phones and specified electronic components.

### 3.3 BIS Compulsory Registration Scheme (CRS)
- **Statutory Order**: Electronics and Information Technology Goods (Requirement for Compulsory Registration) Order, 2012 issued under Section 10(1)(p) of the Bureau of Indian Standards Act, 1986 / 2016.
- **Regulatory Requirement**: No person shall manufacture, store for sale, import, or distribute designated electronic goods without obtaining a valid **Registration Number (`R-XXXXXXXX`)** from the Bureau of Indian Standards (BIS).
- **Mandatory Technical Standards**:

| Product Category | Indian Standard (IS) | Core Testing Scope |
|---|---|---|
| **Information Technology Equipment** (Laptops, Desktops, Servers, Tablets) | **IS 13252 (Part 1): 2010** / IEC 60950-1 | Electrical safety, electric shock prevention, heating, mechanical strength, fire hazard. |
| **Secondary Cells & Batteries** (Lithium-ion batteries for portables) | **IS 16046 (Part 1 & 2): 2018** / IEC 62133 | Thermal abuse, overcharge, external short circuit, crush test, forced internal short. |
| **Power Adapters & Audio/Video Equipment** | **IS 616: 2017** / IEC 60065 | Insulation resistance, dielectric strength, abnormal operation, thermal resistance. |
| **LED Luminaires & Drivers** | **IS 15885 (Part 2/Sec 13)** | Safety of lamp controlgear, surge immunity, harmonic emissions. |

- **BIS Standard Mark Labeling**:
  Registered goods must display the BIS Standard Mark and text:
  `IS 13252 (Part 1) / R-XXXXXXXX / www.bis.gov.in`
  placed visibly on the product rating plate and packaging before customs clearance or commercial retail.
