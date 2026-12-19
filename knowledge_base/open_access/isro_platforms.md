# ISRO Open Platforms, Satellite Portals & Planetary Telemetry Archives

## Institutional Overview & Space Infrastructure
The Indian Space Research Organisation (ISRO), Department of Space, Government of India, operates open-access earth observation, planetary science, meteorological, and geospatial computing platforms. This manual catalogs the interfaces, data schemas, API specifications, and telemetry archival formats available for scientific research and automated data ingestion.

---

## 1. Bhuvan Geospatial Platform (`bhuvan.nrsc.gov.in`)

### 1.1 Operating Agency & Architecture
- **Nodal Centre**: National Remote Sensing Centre (NRSC), ISRO, Balanagar, Hyderabad.
- **Standards Conformance**: Open Geospatial Consortium (OGC) specifications for distributed GIS services:
  - **WMS (Web Map Service)**: ISO 19128 standard for serving georeferenced map tile images.
  - **WFS (Web Feature Service)**: ISO 19142 standard for querying and retrieving discrete vector feature geometries.
  - **WMTS (Web Map Tile Service)**: OGC 07-057r7 for pre-rendered, cached spatial map tiles.

### 1.2 Satellite Datasets & Resolutions
- **LISS-III (Linear Imaging Self-Scanning Sensor)**: 23.5-meter spatial resolution, 4-band multispectral (Green, Red, Near-Infrared, Shortwave-Infrared).
- **LISS-IV**: 5.8-meter high-resolution multispectral imagery (Green, Red, NIR) and mono mode.
- **AWiFS (Advanced Wide Field Sensor)**: 56-meter spatial resolution with wide swath (740 km) for synoptic crop monitoring.
- **Cartosat DEM (Digital Elevation Model)**:
  - Cartosat-1 Stereo DEM: 10-meter and 30-meter postings across Indian territory.
- **Thematic GIS Layers**: Land Use / Land Cover (LULC 1:50k / 1:250k), Geomorphology, Groundwater Prospects, Disaster Management (real-time flood inundation vectors, forest fire hotspot telemetry).

### 1.3 OGC API Request Parameters
```
GET /bhuvan/wms?SERVICE=WMS
               &VERSION=1.3.0
               &REQUEST=GetMap
               &LAYERS=bhuvan_liss3_india
               &CRS=EPSG:4326
               &BBOX=18.5,72.5,19.5,73.5
               &WIDTH=1024
               &HEIGHT=1024
               &FORMAT=image/png
               &TRANSPARENT=TRUE
```
- **CRS Supported**: `EPSG:4326` (WGS 84 geographic 2D) and `EPSG:3857` (WGS 84 Pseudo-Mercator).
- **Output Formats**: `image/png`, `image/jpeg`, `image/tiff` (GeoTIFF), `application/json` (GeoJSON for WFS).

---

## 2. Bhoonidhi Open Satellite Data Portal (`bhoonidhi.nrsc.gov.in`)

### 2.1 Multi-Mission Satellite Archive
Bhoonidhi is India’s centralized open Earth Observation (EO) data clearinghouse:
- **Resourcesat Series (Resourcesat-1, 2, 2A)**: Continuous multispectral archives since 2003.
- **Oceansat Series (Oceansat-2, 3 / EOS-06)**: Ocean Colour Monitor (OCM-3 with 13 spectral bands) and Ku-band Pencil-Beam Scatterometer for sea-surface wind vectors.
- **RISAT Series (RISAT-1, 2B, 2BR1 / EOS-04)**: C-band Synthetic Aperture Radar (SAR) providing all-weather, day-and-night radar imaging.
- **Cartosat-1**: Stereo imagery for topographic mapping.
- **EOS Series**: EOS-01 (X-band radar), EOS-04 (Radar Imaging Satellite), EOS-06 (Oceansat-3).

### 2.2 REST Search & Ingestion Interface
- **Endpoint**: `https://bhoonidhi.nrsc.gov.in/bhoonidhi/api/search`
- **Method**: `POST` (JSON body)
- **Query Schema**:
  ```json
  {
    "satellite": "RESOURCESAT-2A",
    "sensor": "LISS-3",
    "startDate": "2023-01-01",
    "endDate": "2023-12-31",
    "bbox": [72.8, 18.9, 73.0, 19.1],
    "cloudCover": 10.0,
    "productType": "STANDARD"
  }
  ```
- **Response**: Array of product descriptors containing unique scene IDs, acquisition timestamps, orbital path/row, quicklook thumbnail URLs, and authenticated download URLs.

---

## 3. ISSDC Planetary & Science Data Archive (`issdc.gov.in`)

### 3.1 Facility & Mission Telemetry Archives
- **Nodal Facility**: Indian Space Science Data Centre (ISSDC), Byalalu, near Bengaluru (housing the Indian Deep Space Network [IDSN] 18m and 32m deep-space antenna arrays).
- **Core Missions & Scientific Payloads**:
  1. **Chandrayaan-1 (2008)**: Terrain Mapping Camera (TMC), Moon Mineralogy Mapper ($M^3$), Sub-keV Atom Reflecting Analyzer (SARA).
  2. **Chandrayaan-2 (2019)**:
     - Orbiter High Resolution Camera (OHRC): 0.25-meter spatial resolution (highest planetary resolution).
     - Imaging Infrared Spectrometer (IIRS): $0.8 \text{ to } 5.0\,\mu\text{m}$ lunar water/hydroxyl signature detection.
     - Dual Frequency Synthetic Aperture Radar (DFSAR): L-band and S-band polarimetric radar.
     - CLASS (X-ray spectrometer) & XSM (Solar X-ray monitor).
  3. **Chandrayaan-3 (2023 - Lunar South Pole Landing)**:
     - *Vikram Lander*: ChaSTE (Chandra’s Surface Thermophysical Experiment), ILSA (Instrument for Lunar Seismic Activity), RAMBHA-LP (Langmuir Probe).
     - *Pragyan Rover*: APXS (Alpha Particle X-ray Spectrometer), LIBS (Laser Induced Breakdown Spectroscope).
  4. **Aditya-L1 (2023 - Sun-Earth L1 Halo Orbit)**:
     - VELC (Visible Emission Line Coronagraph).
     - SUIT (Solar Ultraviolet Imaging Telescope: $200 \text{ to } 400\,\text{nm}$).
     - ASPEX & PAPA (Solar wind plasma analyzers).
     - SoLEXS & HEL1OS (X-ray spectrometers) and Magnetometer.
  5. **AstroSat (2015 - Multi-Wavelength Space Observatory)**:
     - UVIT (Ultraviolet Imaging Telescope: FUV and NUV).
     - LAXPC (Large Area X-ray Proportional Counter: 3-80 keV).
     - SXT (Soft X-ray Telescope) and CZTI (Cadmium Zinc Telluride Imager: 10-150 keV).
  6. **Mars Orbiter Mission (Mangalyaan - 2013)**:
     - Mars Colour Camera (MCC), Thermal Infrared Imaging Spectrometer (TIS), Methane Sensor for Mars (MSM).

### 3.2 NASA Planetary Data System (PDS3 / PDS4) Archival Standards
All planetary telemetry stored at ISSDC conforms strictly to the International Planetary Data Alliance (IPDA) standards:
- **PDS3 / PDS4 File Pairs**:
  - Descriptor File (`.LBL` or `.xml`): ASCII metadata describing byte offsets, data types, mission geometry, sensor calibrations, and coordinate reference frames.
  - Data File (`.DAT`, `.TAB`, or `.IMG`): Raw binary table, ASCII table, or uncompressed 16-bit raster image arrays.
- **PDS Label Structure Example**:
  ```
  PDS_VERSION_ID                    = PDS3
  RECORD_TYPE                       = FIXED_LENGTH
  RECORD_BYTES                      = 2048
  FILE_RECORDS                      = 5000
  ^IMAGE                            = "CH2_OHRC_20230823T120000.IMG"
  OBJECT                            = IMAGE
    LINES                           = 5000
    LINE_SAMPLES                    = 1024
    SAMPLE_BITS                     = 16
    SAMPLE_TYPE                     = MSB_UNSIGNED_INTEGER
  END_OBJECT                        = IMAGE
  END
  ```

---

## 4. MOSDAC, VEDAS & IIRS Open Learning

### 4.1 MOSDAC (`mosdac.gov.in`)
- **Nodal Centre**: Space Applications Centre (SAC), ISRO, Ahmedabad.
- **Missions**: INSAT-3D, INSAT-3DR, INSAT-3DS (Advanced Meteorological Satellite), Megha-Tropiques, SARAL-AltiKa, ScatSat-1.
- **Data Formats**: Hierarchical Data Format (HDF5) and Network Common Data Form (NetCDF-4).
- **Key Products**: Half-hourly Cloud Motion Vectors (CMV), Sea Surface Temperature (SST), Quantitative Precipitation Estimates (QPE), Outgoing Longwave Radiation (OLR), Cyclone genesis alerts.

### 4.2 VEDAS (`vedas.sac.gov.in`)
- **Scope**: Visualisation of Earth observation Data and Archival System.
- **Applications**: National Solar Energy and Wind Energy potential calculators, Vegetation index composites (NDVI, NDWI), Hydrological and snow-melt runoff models.

### 4.3 IIRS Open Learning (`iirs.gov.in`)
- **Nodal Centre**: Indian Institute of Remote Sensing, Dehradun.
- **Resources**: Digital photogrammetry manuals, satellite image processing guides, Python/C GIS algorithms, SAR interferometry handbooks, open video lecture archives on Edusat.
