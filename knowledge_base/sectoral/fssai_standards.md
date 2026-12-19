# FSSAI Standards & FoSCoS Regulatory Compliance Architecture

## Statutory Authority & Institutional Governance
- **Primary Legislation**: Food Safety and Standards Act, 2006 (FSS Act 2006, Act No. 34 of 2006).
- **Statutory Authority**: Food Safety and Standards Authority of India (FSSAI), Ministry of Health and Family Welfare, Government of India.
- **Regulatory Framework**: Food Safety and Standards (Licensing and Registration of Food Businesses) Regulations, 2011.
- **National Portal**: Food Safety Compliance System (FoSCoS - `foscos.fssai.gov.in`), replacing the legacy Food Licensing and Registration System (FLRS).

---

## 1. The 14-Digit FSSAI License & Registration Anatomy

Every Food Business Operator (FBO) operating in India must obtain and prominently display a unique 14-digit numeric identifier:

```
  1   2 7   2 3   0 4 2   0 0 1 2 3 4
  ┬   ──┬── ──┬── ───┬─── ─────┬─────
  │     │     │      │         └─ Digits 9-14: 6-Digit Unique Serial Number
  │     │     │      └─────────── Digits 6-8: Jurisdiction / District Authority Code
  │     │     └────────────────── Digits 4-5: Year of Initial Enrollment (e.g., 23 = 2023)
  │     └──────────────────────── Digits 2-3: State / Central Code (00 = Central, 27 = UP [FSSAI Schedule])
  └────────────────────────────── Digit 1: Category Identifier (1 = License, 2 = Registration)
```

### Detailed Field Breakdown:
1. **Digit 1 - Category Flag**:
   - `1`: FSSAI License (State or Central).
   - `2`: FSSAI Basic Registration (Petty food business operators).
   - *Validation Rule*: Any number beginning with a digit other than `1` or `2` is invalid.
2. **Digits 2–3 - State / Jurisdiction Code**:
   - `00`: Central Licensing Authority (FSSAI HQ / Regional Offices).
   - `01` to `37`: 2-digit numerical State / Union Territory codes governed by the **FSSAI FoSCoS internal statutory schedule** (originally established under FSS Regulations 2011).
   - **CRITICAL STATUTORY DISTINCTION — FSSAI vs GSTN/Census Codes**:
     FSSAI licensing tables assign dedicated state indices that **differ substantially from Census 2011 / GSTN state codes**. FSSAI assigns codes primarily alphabetically across states (01–28) followed by Union Territories (30–35+), with subsequent state bifurcations appended. Downstream systems and C wire parsers must **NEVER assume identity with GSTN state codes**.
     - *Key Divergences*:
       - `07`: FSSAI = **Gujarat** | GSTN = Delhi (GSTN Gujarat is `24`).
       - `15`: FSSAI = **Maharashtra** | GSTN = Mizoram (GSTN Maharashtra is `27`).
       - `24`: FSSAI = **Tamil Nadu** | GSTN = Gujarat (GSTN Tamil Nadu is `33`).
       - `27`: FSSAI = **Uttar Pradesh** | GSTN = Maharashtra (GSTN Uttar Pradesh is `09`).
       - `33`: FSSAI = **Delhi (NCT)** | GSTN = Tamil Nadu (GSTN Delhi is `07`).
       - `12`: FSSAI = **Karnataka** | GSTN = Arunachal Pradesh (GSTN Karnataka is `29`).
       - `00`: FSSAI = **Central Licensing Authority** | GSTN = Not applicable (no central code in GSTIN).

### 1.3 Comprehensive FSSAI vs GSTN State Code Mapping Matrix

| FSSAI Code | State / Union Territory Name | GSTN / Census Code | Divergence Note |
|:---:|---|:---:|---|
| **00** | Central Licensing Authority | N/A | Central licensing has no GSTN state prefix |
| **01** | Andhra Pradesh | 37 (new) / 28 | GSTN 01 is Jammu & Kashmir |
| **02** | Arunachal Pradesh | 12 | GSTN 02 is Himachal Pradesh |
| **03** | Assam | 18 | GSTN 03 is Punjab |
| **04** | Bihar | 10 | GSTN 04 is Chandigarh |
| **05** | Chhattisgarh | 22 | GSTN 05 is Uttarakhand |
| **06** | Goa | 30 | GSTN 06 is Haryana |
| **07** | **Gujarat** | **24** | **CRITICAL: GSTN 07 is Delhi** |
| **08** | Haryana | 06 | GSTN 08 is Rajasthan |
| **09** | Himachal Pradesh | 02 | GSTN 09 is Uttar Pradesh |
| **10** | Jammu & Kashmir | 01 | GSTN 10 is Bihar |
| **11** | Jharkhand | 20 | GSTN 11 is Sikkim |
| **12** | Karnataka | 29 | GSTN 12 is Arunachal Pradesh |
| **13** | Kerala | 32 | GSTN 13 is Nagaland |
| **14** | Madhya Pradesh | 23 | GSTN 14 is Manipur |
| **15** | **Maharashtra** | **27** | **CRITICAL: GSTN 15 is Mizoram** |
| **16** | Manipur | 14 | GSTN 16 is Tripura |
| **17** | Meghalaya | 17 | **Coincidental match (only state identical in both)** |
| **18** | Mizoram | 15 | GSTN 18 is Assam |
| **19** | Nagaland | 13 | GSTN 19 is West Bengal |
| **20** | Odisha | 21 | GSTN 20 is Jharkhand |
| **21** | Punjab | 03 | GSTN 21 is Odisha |
| **22** | Rajasthan | 08 | GSTN 22 is Chhattisgarh |
| **23** | Sikkim | 11 | GSTN 23 is Madhya Pradesh |
| **24** | **Tamil Nadu** | **33** | **CRITICAL: GSTN 24 is Gujarat** |
| **25** | Tripura | 16 | GSTN 25 is Daman & Diu |
| **26** | Uttarakhand | 05 | GSTN 26 is Dadra & Nagar Haveli |
| **27** | **Uttar Pradesh** | **09** | **CRITICAL: GSTN 27 is Maharashtra** |
| **28** | West Bengal | 19 | GSTN 28 is Andhra Pradesh |
| **29** | Telangana (Transition) / Karnataka | 36 / 29 | Assigned post-bifurcation in early FoSCoS |
| **30** | Chandigarh | 04 | GSTN 30 is Goa |
| **31** | Andaman & Nicobar Islands | 35 | GSTN 31 is Lakshadweep |
| **32** | Dadra & Nagar Haveli and Daman & Diu | 26 | GSTN 32 is Kerala |
| **33** | **Delhi (NCT)** | **07** | **CRITICAL: GSTN 33 is Tamil Nadu** |
| **34** | Lakshadweep | 31 | GSTN 34 is Puducherry |
| **35** | Puducherry | 34 | GSTN 35 is Andaman & Nicobar |
| **36** | Telangana | 36 | Modern FoSCoS schedule |
| **37** | Ladakh | 38 | Post-2019 UT reorganization |
3. **Digits 4–5 - Year of Enrollment**:
   - 2-digit year representation indicating the calendar year in which the license was first granted or applied for (e.g., `21` = 2021, `24` = 2024).
4. **Digits 6–8 - Jurisdiction / District Authority Code**:
   - 3-digit numerical code designating the specific district officer, designated officer, or enrolling sub-jurisdiction within the state.
5. **Digits 9–14 - Sequential Serial Number**:
   - 6-digit zero-padded running sequential serial number allocated uniquely within the designated authority.

---

## 2. Licensing Tiers & Turnover Thresholds

FSSAI classifies food operations into three distinct regulatory tiers based on production scale, annual turnover, and jurisdictional operational territory:

| Regulatory Tier | Annual Turnover Ceiling | Production / Operational Capacity Limits | Licensing Authority |
|---|---|---|---|
| **Basic Registration** (Form A) | Annual Turnover $\le \text{₹12 Lakhs}$ | Petty manufacturers, small hawkers, temporary stall holders, slaughtering $\le 2$ large or 10 small animals/day, milk handling $\le 500$ L/day. | Registering Authority (Food Safety Officer at Taluka/Municipality level) |
| **State License** (Form B) | $\text{₹12 Lakhs} < \text{Turnover} \le \text{₹20 Crore}$ | Milk processing $501 \text{ to } 50,000 \text{ L/day}$; slaughtering $3 \text{ to } 50$ large animals/day; meat processing up to $500 \text{ kg/day}$; all 3-star/4-star hotels. | Designated Officer (District Food Safety Department) |
| **Central License** (Form B) | Annual Turnover $> \text{₹20 Crore}$ | Milk $> 50,000 \text{ L/day}$; slaughter $> 50$ large animals/day; 100% Export Oriented Units (EOUs); Importers; Food premises at Central Govt agencies (Airports, Seaports, Defense, Railways); 5-star & above hotels. | Central Licensing Authority (FSSAI Regional Offices) |

---

## 3. FoSCoS Digital Workflows & Compliance Mandates

### 3.1 Digital Application & Renewal Workflows
- **Standardized Kind of Business (KoB)**: FoSCoS uses standardized KoB classifications (Manufacturer, Importer, Distributor, Wholesaler, Retailer, Transporter, Storage, Food Service).
- **Mandatory Annual Return (Form D-1)**: Manufacturers and importers must digitally submit Form D-1 by May 31 of every financial year detailing production volumes, raw materials consumed, and sales quantities. Non-filing incurs a statutory penalty of ₹100 per day of delay up to a maximum of 5 times the annual license fee.

### 3.2 Food Safety Display Boards (FSDB)
FBOs must prominently display color-coded Food Safety Display Boards at customer-facing entry points:
- **Color Coding**:
  - Purple: Restaurant / Eating establishments.
  - Green: Fruits and vegetables retail.
  - Blue: Meat retail.
  - Brown: Bakery.
  - Yellow: Milk and dairy.
- **Mandatory Contents**:
  1. The 14-digit FSSAI License/Registration Number in large font.
  2. 10 Golden Food Safety & Hygiene Rules specific to the sector.
  3. Consumer feedback mechanism via WhatsApp (`+91 9868686868`) and FoSCoS portal consumer grievances.

### 3.3 Hygiene Ratings & Schedule 4 Sanitary Audits
- **Schedule 4 Requirements**: Mandatory compliance with Schedule 4 Part II (General Requirements on Hygienic and Sanitary Practices to be followed by all Food Business Operators):
  - Location and surroundings: Away from polluted industrial areas and open drains.
  - Layout and design: Separation of clean and dirty zones to avoid cross-contamination.
  - Potable water standards: Conforming strictly to IS 10500 standards with periodic microbiological testing.
  - Pest control: Documented insect and rodent control contracts; absolute ban on toxic bait exposure in food handling zones.
  - Personnel hygiene: Clean workwear, headgear, annual medical examination for contagious diseases (Form IX).
- **Hygiene Rating Scheme**: 5-tier audit scale (1 to 5 smiles) awarded by FSSAI-recognized Third Party Food Safety Auditing agencies.

---

## 4. Systems C Validation Engine

```c
/* Pure C99/C11 FSSAI 14-Digit Validator */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef enum {
    FSSAI_CAT_LICENSE      = 1,
    FSSAI_CAT_REGISTRATION = 2,
    FSSAI_CAT_INVALID      = 0
} FssaiCategory;

typedef struct {
    FssaiCategory category;
    uint8_t state_code;         /* 0 = Central, 1-37 = State */
    uint8_t year_enrolled;      /* e.g., 23 */
    uint16_t jurisdiction_code; /* 3-digit district */
    uint32_t serial_number;     /* 6-digit serial */
    bool is_valid;
} FssaiLicenseInfo;

int fssai_validate_format(const char *license_str, size_t len, FssaiLicenseInfo *out_info);

/* Pure C99/C11 FSSAI State Code Lookup & Cross-Reference Architecture */

typedef struct {
    uint8_t fssai_code;
    uint8_t gstn_code;          /* 0 indicates Central or unmapped */
    const char *state_name;
    const char *iso_subdivision;/* ISO 3166-2:IN */
} FssaiStateEntry;

static const FssaiStateEntry FSSAI_STATE_LUT[38] = {
    [0]  = { 0,   0, "Central Licensing Authority", "IN-CT" },
    [1]  = { 1,  37, "Andhra Pradesh",              "IN-AP" },
    [2]  = { 2,  12, "Arunachal Pradesh",          "IN-AR" },
    [3]  = { 3,  18, "Assam",                      "IN-AS" },
    [4]  = { 4,  10, "Bihar",                      "IN-BR" },
    [5]  = { 5,  22, "Chhattisgarh",               "IN-CT" },
    [6]  = { 6,  30, "Goa",                        "IN-GA" },
    [7]  = { 7,  24, "Gujarat",                    "IN-GJ" }, /* GSTN 07 is Delhi */
    [8]  = { 8,   6, "Haryana",                    "IN-HR" }, /* GSTN 08 is Rajasthan */
    [9]  = { 9,   2, "Himachal Pradesh",           "IN-HP" }, /* GSTN 09 is Uttar Pradesh */
    [10] = { 10,  1, "Jammu & Kashmir",            "IN-JK" },
    [11] = { 11, 20, "Jharkhand",                  "IN-JH" },
    [12] = { 12, 29, "Karnataka",                  "IN-KA" },
    [13] = { 13, 32, "Kerala",                     "IN-KL" },
    [14] = { 14, 23, "Madhya Pradesh",             "IN-MP" },
    [15] = { 15, 27, "Maharashtra",                "IN-MH" }, /* GSTN 15 is Mizoram */
    [16] = { 16, 14, "Manipur",                    "IN-MN" },
    [17] = { 17, 17, "Meghalaya",                  "IN-ML" }, /* Identical in both */
    [18] = { 18, 15, "Mizoram",                    "IN-MZ" },
    [19] = { 19, 13, "Nagaland",                   "IN-NL" },
    [20] = { 20, 21, "Odisha",                     "IN-OR" },
    [21] = { 21,  3, "Punjab",                     "IN-PB" },
    [22] = { 22,  8, "Rajasthan",                  "IN-RJ" },
    [23] = { 23, 11, "Sikkim",                     "IN-SK" },
    [24] = { 24, 33, "Tamil Nadu",                 "IN-TN" }, /* GSTN 24 is Gujarat */
    [25] = { 25, 16, "Tripura",                    "IN-TR" },
    [26] = { 26,  5, "Uttarakhand",                "IN-UT" },
    [27] = { 27,  9, "Uttar Pradesh",              "IN-UP" }, /* GSTN 27 is Maharashtra */
    [28] = { 28, 19, "West Bengal",                "IN-WB" },
    [29] = { 29, 36, "Telangana",                  "IN-TG" },
    [30] = { 30,  4, "Chandigarh",                 "IN-CH" },
    [31] = { 31, 35, "Andaman & Nicobar Islands",  "IN-AN" },
    [32] = { 32, 26, "Dadra & Nagar Haveli and Daman & Diu", "IN-DH" },
    [33] = { 33,  7, "Delhi",                      "IN-DL" }, /* GSTN 33 is Tamil Nadu */
    [34] = { 34, 31, "Lakshadweep",                "IN-LD" },
    [35] = { 35, 34, "Puducherry",                 "IN-PY" },
    [36] = { 36, 36, "Telangana (Subsequent)",     "IN-TG" },
    [37] = { 37, 38, "Ladakh",                     "IN-LA" }
};

static inline const FssaiStateEntry *fssai_lookup_state(uint8_t fssai_code) {
    if (fssai_code > 37U) {
        return NULL;
    }
    return &FSSAI_STATE_LUT[fssai_code];
}

static inline int8_t fssai_to_gstn_code(uint8_t fssai_code) {
    const FssaiStateEntry *entry = fssai_lookup_state(fssai_code);
    if (!entry || entry->fssai_code == 0U) {
        return -1; /* Central Licensing Authority has no GSTN state code */
    }
    return (int8_t)entry->gstn_code;
}
```

### Parsing Invariants:
1. Input string length must equal exactly 14 characters.
2. Every character must be an ASCII digit (`'0'` to `'9'`).
3. Digit 0 must be ASCII `'1'` or `'2'`.
4. State code must fall within valid range `[0, 37]`.
