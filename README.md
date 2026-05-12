# Lightweight Event-Driven Edge Surveillance System Using ESP32-CAM

## Abstract
This repository presents a lightweight event-driven edge surveillance architecture built around the ESP32-CAM platform. The system performs local motion-aware image capture at the edge and uploads only relevant frames to Azure Blob Storage, reducing continuous streaming overhead, cloud storage consumption, and bandwidth usage. The design is intended for low-cost IoT surveillance scenarios where efficiency, responsiveness, and deployment simplicity are more important than continuous video retention.

## 1. Introduction
Conventional CCTV deployments typically record continuously, which creates persistent storage pressure, unnecessary network traffic, and higher operational cost. In contrast, this project uses edge computing to make capture decisions locally on the device. The ESP32-CAM acts as both sensor and processor: it acquires image frames, estimates motion using a lightweight intensity comparison method, and transmits only event-triggered images to the cloud.

The result is a practical surveillance pipeline for remote monitoring, smart campuses, laboratories, industrial entry points, and similar environments where the scene is mostly static and only occasional activity requires archival evidence.

## 2. Project Objectives
The project is designed to achieve the following objectives:

1. Detect motion locally on the ESP32-CAM without relying on a server-side analytics pipeline.
2. Upload only motion-triggered images to Azure Blob Storage.
3. Reduce storage consumption compared with continuous CCTV recording.
4. Minimize bandwidth use by avoiding unnecessary uploads.
5. Provide a reproducible research prototype for edge-based IoT surveillance.

## 3. Repository Structure
```text
ESP32-Edge-Surveillance/
├── .gitignore
├── README.md
├── LICENSE
├── code/
│   ├── board_config.h
│   ├── secrets.h.example
│   └── secrets.h
│   └── edge_surveillance.ino
├── images/
│   ├── architecture.png
│   ├── results.png
│   └── esp32cam.jpg
├── docs/
│   └── research_paper.pdf
└── dataset/
	├── cloud_dataset/
	└── edge_dataset/
```

The image, PDF, and dataset folders are included as repository placeholders so the project structure is ready for publication. Add your final figures, paper, and datasets when preparing the public release.

## 4. System Architecture
The system is organized into three main layers:

### 4.1 Edge Layer
The ESP32-CAM performs image acquisition and motion estimation directly on-device. This layer is responsible for the first decision point: whether the frame represents a meaningful event.

### 4.2 Communication Layer
When motion is detected, the device builds an HTTPS request and uploads the captured JPEG image to Azure Blob Storage using a SAS-authenticated endpoint.

### 4.3 Cloud Layer
Azure Blob Storage acts as the evidence repository. Only event-triggered images are stored, which simplifies retention and reduces the cloud footprint.

## 5. Methodology
The methodology follows an event-driven edge workflow:

1. Initialize Wi-Fi and camera hardware.
2. Capture a JPEG frame from the ESP32-CAM.
3. Compute a lightweight frame intensity signature.
4. Compare the current signature with the previous one.
5. If the difference exceeds a threshold, treat the scene as motion.
6. Apply a cooldown interval to prevent repeated uploads.
7. Upload the image to Azure Blob Storage with a unique filename.
8. Return the frame buffer and continue monitoring.

This approach avoids continuous video encoding and removes the need for a more expensive always-on backend.

## 6. Algorithm Explanation
The detection method used in this prototype is intentionally simple so it can run within the memory and CPU constraints of the ESP32-CAM.

### Algorithm Summary
1. Capture a camera frame.
2. Traverse the buffer at a fixed step size to estimate total intensity.
3. Store the current intensity as the scene signature.
4. Compare the current signature with the previous signature.
5. If the absolute difference is greater than the threshold, mark motion as detected.
6. If the cooldown timer has expired, upload the frame.

### Why This Works
The algorithm does not attempt object classification or full pixel-level subtraction. Instead, it uses a compact statistical proxy for scene change. This keeps execution lightweight while remaining adequate for environments where abrupt lighting or human movement produces measurable frame-level differences.

## 7. Motion Detection Explanation
Motion detection is implemented through a lightweight intensity comparison method. The system samples bytes from the JPEG buffer at regular intervals and accumulates them into a simple signature. The previous signature is retained in memory and used as the baseline for the next frame.

If the difference between consecutive signatures exceeds the configured threshold, the scene is considered to have changed significantly. A cooldown guard prevents duplicate uploads during the same event window.

This approach is intentionally minimalistic. It is suitable for embedded deployments where RAM is limited and image-processing libraries would introduce unnecessary overhead.

## 8. Edge Computing Explanation
Edge computing shifts computation closer to the data source. In this project, the ESP32-CAM performs local inference-like decision-making instead of continuously streaming raw video to a server.

### Benefits of Edge Processing
- Lower bandwidth consumption
- Reduced cloud storage requirements
- Faster event response
- Better suitability for intermittent connectivity
- Reduced cost for long-term monitoring

By processing frames locally, the system only sends evidence that is likely to matter, which is the core efficiency advantage of the design.

## 9. Azure Integration Explanation
Azure Blob Storage is used as the cloud archive for event images. The ESP32-CAM constructs a file-specific upload URL by combining the storage endpoint, a generated filename, and a Shared Access Signature token.

### Integration Flow
1. Generate a unique filename for the event image.
2. Append the SAS token to the blob endpoint.
3. Send the JPEG payload with `PUT`.
4. Set the `x-ms-blob-type` header to `BlockBlob`.
5. Store the uploaded object in the target container.

### Practical Notes
- Use a least-privilege SAS token.
- Rotate credentials regularly.
- Prefer container-specific access rather than account-wide permissions.
- Keep the blob naming convention timestamp-based for traceability.

## 10. Project Workflow
The operational workflow is as follows:

1. Power the ESP32-CAM and connect it to Wi-Fi.
2. Initialize the camera sensor configuration.
3. Capture frames continuously at a controlled interval.
4. Compute an intensity signature for each frame.
5. Compare it to the previous signature.
6. When motion is detected, upload the event image to Azure.
7. Wait for the cooldown period before accepting another upload.
8. Repeat the cycle as a continuous surveillance loop.

## 11. Hardware Requirements
- ESP32-CAM development board
- FTDI programmer or USB-to-serial adapter
- Stable 5V power supply
- Wi-Fi access point or router
- Optional microSD support if local buffering is later added

## 12. Software Requirements
- Arduino IDE or PlatformIO
- ESP32 board package for Arduino
- Wi-Fi-enabled network configuration
- Azure Storage account with Blob container
- Azure SAS token for secure uploads

## 12.1 Secure Configuration
Sensitive values are stored in `code/secrets.h`, which is excluded from version control by `.gitignore`. The repository also includes `code/secrets.h.example` as a safe template for new deployments.

Recommended workflow:

1. Copy `code/secrets.h.example` to `code/secrets.h`.
2. Replace the placeholder Wi-Fi and Azure SAS values with your own credentials.
3. Keep the actual `code/secrets.h` file private and never upload it to GitHub.

## 13. Setup and Configuration
### Arduino Setup
1. Install the ESP32 board support package in the Arduino IDE.
2. Select the correct ESP32-CAM board profile.
3. Open `code/edge_surveillance.ino`.
4. Copy `code/secrets.h.example` to `code/secrets.h` and update the Wi-Fi and Azure credentials.
5. Verify that the pin mapping in `code/board_config.h` matches your ESP32-CAM module.
6. Compile and upload the sketch using a USB-to-serial adapter.

### Azure Setup
1. Create or select a Blob Storage account.
2. Create a container for surveillance images.
3. Generate a SAS token with upload permissions.
4. Set the token expiry to a controlled maintenance window.
5. Confirm that the endpoint path matches the container name.

## 14. Comparison With Traditional CCTV Systems
| Aspect | Traditional CCTV | Proposed Edge Surveillance |
|---|---|---|
| Capture mode | Continuous video | Event-driven snapshots |
| Storage usage | High | Low |
| Network traffic | Continuous | Intermittent |
| Processing location | Central server/NVR | Device edge |
| Cost efficiency | Lower over short term, higher long term | Better for sparse-motion scenes |
| Scalability | Storage-heavy | Lightweight and scalable |

The proposed design is especially effective in low-activity environments where continuous recording offers little value relative to its storage cost.

## 15. Results
The prototype demonstrates that event-driven capture can significantly reduce cloud storage usage compared with always-on CCTV recording. Since the system uploads only frames associated with motion, redundant data is filtered out at the source.

### Observed Outcomes
- Lower upload frequency
- Reduced storage footprint in Azure Blob Storage
- Lower bandwidth usage during idle periods
- Simpler evidence management for security review

For publication, include your measured storage reduction, upload count reduction, latency observations, and any deployment benchmarks in the `images/results.png` figure and the final research paper.

## 16. Future Scope
The current prototype can be extended in several directions:

- Add object detection to distinguish humans from background motion.
- Store metadata such as timestamps, camera ID, and event severity.
- Integrate local buffering for offline capture.
- Support multi-camera deployments.
- Add SMS, email, or push notifications for alerts.
- Replace the simple intensity heuristic with a more robust edge vision model.

## 17. References
1. Espressif Systems. ESP32-CAM documentation and technical reference material.
2. Microsoft Azure. Azure Blob Storage documentation.
3. Arduino. Official Arduino IDE and ESP32 board package documentation.
4. Edge computing and IoT surveillance literature on event-driven monitoring.

## 18. License
This project is distributed under the MIT License. See the [LICENSE](LICENSE) file for full terms.

## 18.1 GitHub and Zenodo Readiness
This repository layout is intentionally structured for GitHub publication, DOI archiving through Zenodo, and future manuscript submission. The code is separated from documentation, figures, and datasets so that releases can be tagged reproducibly.

## 19. Research Paper Note
The `docs/research_paper.pdf` path is reserved for the formal manuscript associated with this project. Replace the placeholder with the final accepted or submitted paper when preparing the release archive.

## 20. Summary
This repository provides a compact, research-oriented implementation of edge-based surveillance for low-resource IoT environments. The core contribution is the combination of local motion detection, event-based capture, and Azure-backed storage optimization on an ESP32-CAM platform.