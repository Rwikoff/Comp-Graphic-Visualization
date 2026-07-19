# OpenGL Zen Garden Simulation
<img width="1002" height="645" alt="579658896-60f33c52-a53f-473f-b8f4-fe7798311400" src="https://github.com/user-attachments/assets/07374abd-85dd-4785-9bcc-0c4a5254e398" />

A 3D simulation replicating a Zen garden environment, built to demonstrate complex spatial reasoning, modular scene assembly, and low-level memory buffer management. This project utilizes geometric primitives and transformations to render organic and man-made forms within a digital space.

### 🛠️ Core Technologies
* **Language:** C++
* **Graphics API:** OpenGL
* **Mathematical Concepts:** Linear Algebra, Vector Calculus, Matrix Transformations (MVP)

### 🚀 Key Features
* **6-DOF Camera System:** Fully navigable environment with six degrees of freedom.
* **Custom Controls:** Keyboard navigation using WASD for horizontal/depth traversal and QE for vertical elevation, alongside mouse scroll wheel integration for dynamic camera speed adjustments.
* **Dynamic Rendering:** Real-time toggling between Perspective (P) and Orthographic (O) displays, including programmed pitch resets for precise edge-on plane viewing. 
* **Advanced Lighting:** Implementation of the Phong lighting model, utilizing a primary Directional Light for global illumination and a secondary Point Light to eliminate complete shadows.

### 🧠 Technical Implementation
To ensure scalable and maintainable architecture, the application relies on a modular code structure separating initialization from rendering logic. 
* Developed centralized hubs like `SetupSceneLights()` and `DefineObjectMaterials()` for highly reusable visual parameters. 
* Utilized a `SetTransformations()` helper function to abstract complex matrix multiplication, encapsulating translation, rotation, and scaling into single calls to keep the render loop readable and efficient.
