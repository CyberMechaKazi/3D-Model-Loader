# 🏜️ OpenGL Skybox & 3D Model Loader

## 📖 About the Project

This project is an interactive **3D Model Loader** created with **C++ and OpenGL/GLUT**. It loads Wavefront `.obj` models and displays them inside a textured desert **skybox**.

The project demonstrates important computer graphics concepts such as **3D model loading, texture mapping, lighting, camera movement, model rotation, and skybox rendering**. 🎨🎮

---

## ✨ Features

* 🏜️ Textured desert skybox environment
* 🧊 Textured cube model
* 🐇 Textured bunny model
* 🌳 Textured trunk model
* 🎨 OBJ model and texture loading
* 💡 OpenGL lighting and material effects
* 🔄 Model rotation
* 🌎 Skybox rotation
* 🎥 Camera movement and zoom
* 🖱️ Mouse-controlled model switching
* 🌲 Cylindrical texture mapping for the trunk
* ✨ Automatic normal generation for models when needed

The program loads the **cube, bunny, and trunk** models and assigns their corresponding textures.

---

## 🛠️ Technologies Used

* 💻 **C++**
* 🎨 **OpenGL**
* 🪟 **GLUT / FreeGLUT**
* 🖼️ **SOIL2** for loading textures
* 📦 **Wavefront OBJ** files for 3D models

SOIL2 is used to load image files and convert them into OpenGL textures.

---

## 🎮 Controls

| Control            | Action                             |
| ------------------ | ---------------------------------- |
| `W` / `S`          | 🌎 Rotate skybox up/down           |
| `A` / `D`          | 🌎 Rotate skybox left/right        |
| `Arrow Keys`       | 🔄 Rotate the current 3D model     |
| `J` / `L`          | 🎥 Move camera left/right          |
| `I` / `K`          | 🎥 Move camera up/down             |
| `Z` / `X`          | 🔍 Zoom in/out                     |
| `Left Mouse Click` | 🖱️ Switch between 3D models       |
| `O`                | 🎯 Reset camera                    |
| `Space`            | 🔄 Reset camera, model, and skybox |
| `Q` / `ESC`        | 🚪 Exit program                    |

These keyboard and mouse controls are implemented directly in the GLUT input callbacks.

---

## 🖼️ Textures

The project uses several textures to create different visual surfaces:

* 🐇 `bunny.jpg` — decorative texture for the bunny
* 🌋 `model0.jpg` — lava-style texture for the cube
* 🟤 `model1.jpg` — additional surface texture
* 🌳 `model3.jpg` — bark texture for the trunk
* 🏜️ `skybox.png` — desert environment texture

The skybox texture is divided across **six faces** to surround the scene and create the appearance of a large 3D environment.

---

## 🧠 Graphics Concepts Demonstrated

### 🌎 Skybox

A **skybox** is a large textured cube surrounding the scene. It creates the illusion that the 3D world extends far into the distance.

### 🎨 Texture Mapping

**Texture mapping** places a 2D image onto the surface of a 3D object.

### 💡 Lighting

OpenGL lighting adds brightness, shadows, and shiny highlights to make the models appear more three-dimensional.

### 📦 OBJ Model Loading

The program reads `.obj` files and extracts their **vertices, texture coordinates, normals, and triangle faces** for rendering.

### 🌲 Cylindrical UV Mapping

The trunk receives automatically generated cylindrical texture coordinates so the bark texture can wrap around its surface.

---

## 🚀 Running the Project

Make sure **OpenGL, GLUT/FreeGLUT, and SOIL2** are properly installed and linked.

Keep the required files organized in the expected folders:

```text
Project/
├── main.cpp
├── models/
│   ├── cube.obj
│   ├── bunny.obj
│   └── trunk.obj
└── images/
    ├── skybox.png
    ├── model0.jpg
    ├── bunny.jpg
    └── model3.jpg
```

Then compile and run the C++ program. The application opens in **full-screen mode** and allows you to interact with the scene using the keyboard and mouse.

---

## 🎯 Project Goal

The goal of this project is to practice building an interactive 3D graphics application while learning how **models, textures, lighting, cameras, and skyboxes** work together in OpenGL. 🚀🎨
