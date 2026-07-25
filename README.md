# Volcanic Eruption Simulation (Computer Graphics Project)

A dynamic 2D and 3D computer graphics simulation showcasing a volcanic eruption and a subsequent urban evacuation. Developed using **C++** and **OpenGL (GLUT)**, this project demonstrates several fundamental computer graphics algorithms, coordinate transformations, custom particle systems, and interactive shading effects.

---

## 🌋 Project Overview

The simulation proceeds through five distinct segments (or phases) with a seamless, timing-driven progression that culminates in a fully 3D interactive overview of the aftermath.

### **Segment 1: Volcano Awakens**
* **Concepts Demonstrated:**
  * **Gradient Shading** used dynamically on the sky dome.
  * **DDA Algorithm** for rendering structural grid lines and base elements.
  * **Bresenham Line Algorithm** for pixel-perfect transmission antennas.
  * **Midpoint Circle Algorithm** to render the sun/crater indicators.
  * **Alpha Blending** for realistic volcanic smoke particles.

### **Segment 2: Drone Approach**
* **Concepts Demonstrated:**
  * **Translation** of the drone flying across the screen.
  * **Rotation** of the drone rotors on their respective axes.
  * **Scaling** of coordinates to simulate perspective and depth.
  * **Traffic Idle System** representing calm urban activity prior to the event.

### **Segment 3: Probe Drop**
* **Concepts Demonstrated:**
  * **Cohen-Sutherland Line Clipping** to restrict the drone signal/laser graphics within the defined boundary constraints.
  * **Gravity Simulation** using basic physical acceleration formulas on the dropping sensor probe.
  * **Lerp Transitions** for smooth linear interpolations.
  * **Particle System** simulating probe thruster propellants.

### **Segment 4: Eruption & Panic**
* **Concepts Demonstrated:**
  * **Particle Physics** simulating magma splash, fire, and rising volcanic smoke.
  * **Polygon Expansion** to model flowing lava flooding the valley.
  * **Shearing Transformations** to animate the collapsing structural elements of buildings.
  * **Autonomous Escape AI** governing local vehicle collisions and high-speed evacuation behaviors away from the hazard zone.

### **Segment 5: 3D Aftermath**
* **Concepts Demonstrated:**
  * **Perspective Projection** dynamically transitioning the camera viewport from 2D ortho to 3D space.
  * **gluLookAt Camera** performing a smooth orbiting pan around the smoking volcano.
  * **Emissive Lighting** on the lava veins running down the mountain.
  * **Depth Queuing (GL_FOG)** simulating dense volcanic ash covering the scene.
  * **Specular Materials** reflecting the volcanic light onto the remaining structures.

---

## 🛠️ Build and Setup

### **Prerequisites**
To compile and run this application, you need:
* A C++ compiler (e.g., `g++` or MinGW on Windows).
* The **GLUT (OpenGL Utility Toolkit)** external libraries (e.g., `freeglut`).

---

### **Option 1: Importing into Code::Blocks (Recommended)**
This project includes pre-configured project files for the **Code::Blocks IDE**:
1. Open Code::Blocks.
2. Select **File > Open...** and open `group 46 - volcano.cbp`.
3. Set your build target to `Debug` or `Release`.
4. Click **Build and Run** (F9).

---

### **Option 2: Compiling via Command Line (MinGW/GCC)**
Using `g++`, you can manually compile all files and link them with the OpenGL/GLUT libraries:

```bash
g++ main.cpp -o volcano_simulation -lfreeglut -lopengl32 -lglu32
```
*Note: Make sure compile targets match your system's architecture (32-bit vs. 64-bit) for the installed GLUT libraries.*

---

## 🎮 Controls

The simulation automatically loops through the timing phases. However, the user can interact using the keyboard:

| Key | Action |
| --- | --- |
| `S` / `s` | Toggle Retro Scanline Overlay on/off |
| `Esc` | Immediately exit the simulation |

---

## 📈 System Metrics Visualized
The upper HUD panel displays real-time simulated telemetry:
* **Mission Time**: Total elapsed seconds in the simulation.
* **Volcano Temperature**: Dynamically spikes up to `2000 °C` during eruption periods.
* **Lava Flood Level**: Gauges progress of lava spread in meters.
