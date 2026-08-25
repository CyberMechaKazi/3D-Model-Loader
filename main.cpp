/*
CSCI-172
Poject #5 - Model Loader
Student Name: KAZI ISLAM
Student ID: 302148588
*/

// Include the C++ string library so we can use std::string
#include<string>

#ifndef GL_CLAMP_TO_EDGE
// If GL_CLAMP_TO_EDGE is not defined by the system headers, define it ourselves
#define GL_CLAMP_TO_EDGE 0x812F   // in case your headers don't define it
#endif

#ifdef __APPLE__
// On Apple systems use this version of the GLUT header
#include <GLUT/glut.h>
#else
// On other systems use the standard GLUT header
#include <GL/glut.h>
#endif


// Include standard C library header for general utilities (like exit)
#include <stdlib.h>
// Include iostream so we can print text to the console with std::cout
#include <iostream>

// Include SOIL2 library header to load images as OpenGL textures
#include <SOIL2.h>


#ifdef FREEGLUT
    // If we use FreeGLUT, set the multi-sample option to 8 (anti-aliasing)
    glutSetOption(GLUT_MULTISAMPLE, 8); // Enable 8x multi-sample anti-aliasing (smooth edges)
#endif

#ifndef GLUT_MULTISAMPLE
// If GLUT_MULTISAMPLE is not defined, define it with this value
#define GLUT_MULTISAMPLE 0x200000 // Define GLUT multi-sample flag if not defined
#endif

// Include again (some are repeated, but code still works)
// General utility functions like exit()
#include <stdlib.h>      // For general utilities like exit()
// iostream for console output
#include <iostream>      // For printing messages to console
// SOIL2 for loading textures into OpenGL
#include <SOIL2.h>       // For loading textures (Simple OpenGL Image Library)
// math.h for math functions like sin, cos, atan2, sqrt, etc.
#include <math.h>        // For mathematical functions like sin, cos, etc.
// vector for dynamic arrays (std::vector)
#include <vector>
// fstream for reading files from disk (like .obj files)
#include <fstream>
// sstream for string streams (to parse lines)
#include <sstream>
// string for std::string type
#include <string>

// --- Forward declarations for GLUT callbacks ---
// Tell the compiler that these functions exist and will be defined later
static void onRender();
static void onReshape(int w, int h);
static void onAsciiKey(unsigned char key, int x, int y);
static void onSpecialKey(int key, int x, int y);
static void onMouse(int button, int state, int x, int y);
static void onIdle();



// ---- Vec3 struct: represents a 3D vector with x, y, z values
struct Vec3 {
    float x, y, z;  // Coordinates in 3D space (x, y, z)
    Vec3(): x(0), y(0), z(0) {} // Default constructor initializes x, y, z to 0
    Vec3(float ix, float iy, float iz): x(ix), y(iy), z(iz) {} // Constructor with 3 float values
    Vec3 operator+(const Vec3& o) const { return Vec3(x+o.x, y+o.y, z+o.z); } // Add two Vec3 vectors and return result
};

// ---- Vec2 struct: 2D texture coordinates ----
struct Vec2 {
    float u, v;           // Texture coordinates (u = horizontal, v = vertical)
    Vec2() : u(0), v(0) {}                 // Default constructor sets u and v to 0
    Vec2(float iu, float iv) : u(iu), v(iv) {} // Constructor with two floats
};

// ---- Index for one vertex in a face (triangle) ----
struct Index {
    int v;   // vertex index (which vertex in the vertices array)
    int vt;  // texture coordinate index (-1 if none, meaning no texcoord)
    int vn;  // normal index (which normal in the normals array)
};

// ---- Triangle made of 3 indices ----
struct Triangle {
    Index i[3]; // Each triangle has 3 corners, each corner has v, vt, vn indices
};

// ---- Model data loaded from a Wavefront OBJ file ----
struct Model {
    std::vector<Vec3> vertices;   // v lines → list of all vertex positions
    std::vector<Vec3> normals;    // vn lines → list of all vertex normals
    std::vector<Vec2> texcoords;  // vt lines → list of all texture coordinates
    std::vector<Triangle> tris;   // f lines → list of triangles (faces)
    GLuint texture = 0;           // texture for this model (OpenGL texture ID)
    bool hasTexCoords = false;    // true if model has valid texture coordinates
};

// Global list of models (up to 6 different models)
static Model gModels[6];
// Index of the currently selected model in gModels
static int   gCurrentModel = 0;
// Number of models actually loaded
static int   gModelCount   = 0;

// =============== Global flags & state ===============
// Flag to control wireframe rendering (true = wireframe, false = solid)
static bool wire_mode = false; // Toggles wireframe drawing mode

// ---- Lighting values ----
// Ambient light color: very low, almost no ambient light
static const GLfloat gLightAmb[]  = {0.0f, 0.0f, 0.0f, 1.0f}; // Ambient light (low intensity)
// Diffuse light: main white light color
static const GLfloat gLightDif[]  = {1.0f, 1.0f, 1.0f, 1.0f}; // Diffuse light (main light color)
// Specular light: shiny highlights, white
static const GLfloat gLightSpec[] = {1.0f, 1.0f, 1.0f, 1.0f}; // Specular light (shiny reflection)
// Light position: direction/position of the light source
static const GLfloat gLightPos[]  = {2.0f, 5.0f, 5.0f, 0.0f}; // Light position in 3D space

// ---- Material properties ----
// Material ambient color (base color under ambient light)
static const GLfloat gMatAmb[]    = {0.7f, 0.7f, 0.7f, 1.0f}; // Material ambient color
// Material diffuse color (color when light hits directly)
static const GLfloat gMatDif[]    = {0.8f, 0.8f, 0.8f, 1.0f}; // Material diffuse color
// Material specular color (color of highlight)
static const GLfloat gMatSpec[]   = {1.0f, 1.0f, 1.0f, 1.0f}; // Material specular reflection
// Shininess factor: higher value = smaller, sharper highlight
static const GLfloat gMatShiny[]  = {100.0f};                 // Material shininess (glossiness)

// ---- Camera and rotation variables ----
// Camera position in 3D space
static float camX = 0.0f, camY = 5.0f, camZ = 10.0f; // Camera position
// Point the camera is looking at
static float lookX = 0.0f, lookY = 0.0f, lookZ = 0.0f; // Camera look-at point
// Model rotation angles (degrees) around X and Y axes
static float spinModelX = 0.0f, spinModelY = 0.0f;     // Model rotation angles
// Skybox rotation angles (for rotating the background)
static float spinSkyX   = 0.0f, spinSkyY   = 0.0f;     // Skybox rotation angles

// ---- Texture IDs ----
// Texture ID for the cube
static GLuint texCube = 0; // Texture for cube

// =========================================================
// loadTexture2D
// ---------------------------------------------------------
// This function loads an image file into memory using SOIL,
// creates an OpenGL 2D texture, sets its parameters (wrap and filter),
// uploads the image data to the GPU, and returns the texture ID.
// If loading fails, it prints an error and returns 0.
// =========================================================
static GLuint loadTexture2D(const char* filePath) {
    GLuint id = 0;                            // Will hold the texture ID
    glEnable(GL_TEXTURE_2D);                  // Enable 2D textures in OpenGL
    glGenTextures(1, &id);                    // Generate 1 new texture ID
    glBindTexture(GL_TEXTURE_2D, id);         // Bind this texture so we can work on it

    int w=0, h=0;                             // Variables to store image width and height
    // Load the image file using SOIL as RGBA (4 channels)
    unsigned char* img = SOIL_load_image(filePath, &w, &h, 0, SOIL_LOAD_RGBA); // Load image using SOIL
    if (!img) {                               // If img is null, loading failed
        std::cout << "Texture load failed: " << filePath << "\n"; // Print error message
        return 0;                             // Return 0 to indicate failure
    }

    // Set how texture repeats on the S (horizontal) axis (clamp to edge)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    // Set how texture repeats on the T (vertical) axis (clamp to edge)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Upload the texture image data to the GPU
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, img);

    SOIL_free_image_data(img);                // Free the image data from CPU memory (RAM)

    // Set texture filtering when the texture is scaled down (minified)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    // Set texture filtering when the texture is scaled up (magnified)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return id;                                // Return the created texture ID
}

// =========================================================
// loadOBJ
// ---------------------------------------------------------
// This function reads a Wavefront .OBJ file from disk,
// parses vertex positions (v), texture coordinates (vt),
// normals (vn), and faces (f) into temporary arrays,
// then fills the given Model structure with triangles,
// vertices, normals, and texcoords.
//
// It supports face formats:
//   f v/vt/vn
//   f v//vn
//   f v/vt
//   f v
//
// Returns true if loaded successfully, false otherwise.
// =========================================================
static bool loadOBJ(const char* path, Model& m) {
    std::ifstream file(path);                 // Open the OBJ file using input file stream
    if (!file) {                              // If opening fails
        std::cout << "Cannot open OBJ file: " << path << "\n"; // Print error message
        return false;                         // Return false (failed to load)
    }

    // Temporary arrays to store data while we read the file
    std::vector<Vec3> tempV;                  // Temporary vertices list
    std::vector<Vec3> tempN;                  // Temporary normals list
    std::vector<Vec2> tempT;                  // Temporary texture coordinates list

    std::string line;                         // String to hold each line read from file
    while (std::getline(file, line)) {        // Read the file line by line
        if (line.empty()) continue;           // Skip empty lines

        std::istringstream iss(line);         // Create a string stream from the line
        std::string type;                     // Will store first word (v, vt, vn, f, etc.)
        iss >> type;                          // Read the first word of the line

        if (type == "v") {                    // If line defines a vertex position
            float x, y, z;                    // Variables for vertex coordinates
            if (!(iss >> x >> y >> z)) {      // Try to read x, y, z
                std::cout << "Bad vertex line: " << line << "\n"; // Print error on failure
                continue;                     // Skip this line
            }
            tempV.push_back(Vec3(x, y, z));   // Store the vertex in tempV
        } else if (type == "vt") {            // If line defines a texture coordinate
            float u, v;                       // Variables for texture coordinates
            if (!(iss >> u >> v)) {           // Try to read u and v
                std::cout << "Bad vt line: " << line << "\n"; // Error message
                continue;                     // Skip bad line
            }
            tempT.push_back(Vec2(u, v));      // Store texture coordinate
        } else if (type == "vn") {            // If line defines a normal vector
            float x, y, z;                    // Variables for normal components
            if (!(iss >> x >> y >> z)) {      // Try to read normal x, y, z
                std::cout << "Bad vn line: " << line << "\n"; // Error message
                continue;                     // Skip this line
            }
            tempN.push_back(Vec3(x, y, z));   // Store normal
        } else if (type == "f") {             // If line defines a face (triangle)
            Triangle tri;                     // Create a triangle to fill

            for (int k = 0; k < 3; ++k) {     // OBJ face assumed to be 3 vertices (triangle)
                std::string token;            // Token like "v/vt/vn" or "v//vn" etc.
                if (!(iss >> token)) {        // Try to read the token
                    std::cout << "Bad face line: " << line << "\n"; // Error message
                    break;                    // Stop reading this face
                }

                int vIdx = 0, vtIdx = -1, vnIdx = 0; // Default indices (vtIdx = -1 means no texcoord)

                size_t p1 = token.find('/');  // Find first '/'
                if (p1 == std::string::npos) {
                    // Format: "v" only (no / inside)
                    vIdx = std::stoi(token);  // Convert string to integer index
                } else {
                    size_t p2 = token.find('/', p1 + 1); // Find second '/'
                    std::string sV = token.substr(0, p1); // Part before first '/', vertex index

                    if (p2 == std::string::npos) {
                        // Format: "v/vt"
                        std::string sVT = token.substr(p1 + 1); // Text after first '/'
                        vIdx  = std::stoi(sV);                  // Vertex index
                        vtIdx = std::stoi(sVT);                 // Texcoord index
                    } else {
                        // Format: "v/vt/vn" or "v//vn"
                        std::string sVT = token.substr(p1 + 1, p2 - p1 - 1); // Between first and second '/'
                        std::string sVN = token.substr(p2 + 1);            // After second '/'

                        vIdx = std::stoi(sV);               // Vertex index
                        if (!sVT.empty())
                            vtIdx = std::stoi(sVT);         // Texcoord index if not empty
                        else
                            vtIdx = -1;                     // No vt if empty part
                        vnIdx = std::stoi(sVN);             // Normal index
                    }
                }

                // Convert from 1-based OBJ indices to 0-based C++ indices
                tri.i[k].v  = vIdx  - 1;                    // Store vertex index
                tri.i[k].vt = (vtIdx > 0) ? (vtIdx - 1) : -1; // Store texcoord index or -1
                tri.i[k].vn = vnIdx - 1;                    // Store normal index

                // Basic error checking (check index ranges)
                if (tri.i[k].v < 0 || tri.i[k].v >= (int)tempV.size()) {
                    std::cout << "Vertex index out of range in: " << line << "\n"; // Warning
                }
                if (!tempN.empty() && (tri.i[k].vn < 0 || tri.i[k].vn >= (int)tempN.size())) {
                    std::cout << "Normal index out of range in: " << line << "\n"; // Warning
                }
                if (tri.i[k].vt >= (int)tempT.size()) {
                    std::cout << "Texcoord index out of range in: " << line << "\n"; // Warning
                }
            }
            m.tris.push_back(tri);           // Add the triangle to the model
        }
    }

    // After reading file, copy the temporary data into the Model structure
    m.vertices     = tempV;                  // Copy all vertices
    m.normals      = tempN;                  // Copy all normals
    m.texcoords    = tempT;                  // Copy all texture coordinates
    m.hasTexCoords = !m.texcoords.empty();   // Set flag if we have texcoords

    // Print some information about the loaded model
    std::cout << "Loaded OBJ " << path
              << " V:"  << m.vertices.size()
              << " VT:" << m.texcoords.size()
              << " VN:" << m.normals.size()
              << " Tris:" << m.tris.size() << "\n";

    return true;                             // Successfully loaded
}

// =========================================================
// drawModel
// ---------------------------------------------------------
// This function draws the given Model using OpenGL immediate mode.
// It loops over every triangle, sets the normal, texture coordinate,
// and vertex position for each vertex, and draws GL_TRIANGLES.
//
// If a texture is assigned (texture != 0), it binds that texture
// before drawing.
// =========================================================
static void drawModel(const Model& m) {
    if (m.texture != 0) {                    // If model has a texture ID
        glBindTexture(GL_TEXTURE_2D, m.texture); // Bind that texture
    }

    glBegin(GL_TRIANGLES);                   // Begin drawing triangles

    for (size_t t = 0; t < m.tris.size(); ++t) { // Loop over each triangle
        const Triangle& tri = m.tris[t];         // Reference to current triangle
        for (int k = 0; k < 3; ++k) {            // Loop over 3 vertices of triangle
            const Index& idx = tri.i[k];         // Get indices for this vertex

            // normal
            if (!m.normals.empty() && idx.vn >= 0 && idx.vn < (int)m.normals.size()) {
                const Vec3& n = m.normals[idx.vn]; // Use normal from array
                glNormal3f(n.x, n.y, n.z);         // Set current normal
            }

            // texture coordinate
            if (m.hasTexCoords && idx.vt >= 0 && idx.vt < (int)m.texcoords.size()) {
                const Vec2& tc = m.texcoords[idx.vt];   // Get texture coordinate
                //glTexCoord2f(tc.u, tc.v);            // Original mapping (commented)
                glTexCoord2f(tc.u, 1.0f - tc.v);       // Flip V coordinate for correct orientation

            }

            // vertex
            if (idx.v >= 0 && idx.v < (int)m.vertices.size()) {
                const Vec3& v = m.vertices[idx.v]; // Get vertex position
                glVertex3f(v.x, v.y, v.z);         // Send vertex to OpenGL
            }
        }
    }
    glEnd();                                   // End drawing triangles
}

// =============== Skybox face structure ===============
// This structure holds data for one face (side) of the skybox.
// It has a texture, texture coordinate range, and 4 corner vertices.
struct SkyFace {
    GLuint tex = 0; // Texture ID used for this face
    float u0, u1, v0, v1; // Texture coordinate range on the big sky texture
    Vec3  vtx[4]; // Four corner vertices of this face (quad)

    // =====================================================
    // setup
    // -----------------------------------------------------
    // This method initializes the SkyFace.
    // It stores the texture ID, copies the 4 vertices,
    // and sets the texture coordinate range with a small
    // epsilon (eps) offset to avoid visible seams at the edges.
    // =====================================================
    void setup(GLuint t, const Vec3 verts[4],
               float uu0, float uu1, float vv0, float vv1)
    {
        //const float eps = 0.001f; // Small offset to avoid texture bleeding
        const float eps = 0.001f;  // Small offset so we don't sample exactly on tile borders

        tex = t;                   // Store texture ID
        u0 = uu0 + eps; u1 = uu1 - eps; // Adjust U range slightly inward
        v0 = vv0 + eps; v1 = vv1 - eps; // Adjust V range slightly inward

        for (int i = 0; i < 4; ++i) {
            vtx[i] = verts[i];     // Copy each of the 4 vertices
        }
    }

    // =====================================================
    // draw
    // -----------------------------------------------------
    // This method draws one skybox face as a textured quad.
    // It binds the face's texture, then sends 4 vertices with
    // matching texture coordinates in a GL_QUADS primitive.
    // =====================================================
    void draw() const {
        glBindTexture(GL_TEXTURE_2D, tex); // Bind the texture for this face
        glBegin(GL_QUADS);                 // Begin drawing a quad (4 vertices)
            glTexCoord2f(u0, v0); glVertex3f(vtx[0].x, vtx[0].y, vtx[0].z); // Corner 0
            glTexCoord2f(u1, v0); glVertex3f(vtx[1].x, vtx[1].y, vtx[1].z); // Corner 1
            glTexCoord2f(u1, v1); glVertex3f(vtx[2].x, vtx[2].y, vtx[2].z); // Corner 2
            glTexCoord2f(u0, v1); glVertex3f(vtx[3].x, vtx[3].y, vtx[3].z); // Corner 3
        glEnd();                           // End drawing quad
    }
};

// ---- Global array for 6 skybox faces ----
// gSky[0..5] represent front, back, top, bottom, left, right
static SkyFace gSky[6];

// =========================================================
// drawTexturedCube
// ---------------------------------------------------------
// This function draws a cube centered at the origin with size 1.
// It uses the bound texture (texCube) and draws 6 faces as quads.
// Each face has its own normal and texture coordinates.
// =========================================================
static void drawTexturedCube() {
    glBindTexture(GL_TEXTURE_2D, texCube); // Bind cube texture so it appears on all faces
    glBegin(GL_QUADS);                     // Begin drawing cube using quads (4 vertices per face)
        // Draw Front face (z positive)
        glNormal3f(0,0,1);                // Normal pointing forward
        glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f,  0.5f); // Bottom-left
        glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f,  0.5f); // Bottom-right
        glTexCoord2f(1,1); glVertex3f( 0.5f,  0.5f,  0.5f); // Top-right
        glTexCoord2f(0,1); glVertex3f(-0.5f,  0.5f,  0.5f); // Top-left
        // Draw Back face (z negative)
        glNormal3f(0,0,-1);               // Normal pointing backward
        glTexCoord2f(1,0); glVertex3f(-0.5f, -0.5f, -0.5f); // Bottom-right (back)
        glTexCoord2f(1,1); glVertex3f(-0.5f,  0.5f, -0.5f); // Top-right (back)
        glTexCoord2f(0,1); glVertex3f( 0.5f,  0.5f, -0.5f); // Top-left (back)
        glTexCoord2f(0,0); glVertex3f( 0.5f, -0.5f, -0.5f); // Bottom-left (back)
        // Draw Top face (y positive)
        glNormal3f(0,1,0);                // Normal pointing up
        glTexCoord2f(0,1); glVertex3f(-0.5f, 0.5f,  0.5f);  // Front-left
        glTexCoord2f(0,0); glVertex3f(-0.5f, 0.5f, -0.5f);  // Back-left
        glTexCoord2f(1,0); glVertex3f( 0.5f, 0.5f, -0.5f);  // Back-right
        glTexCoord2f(1,1); glVertex3f( 0.5f, 0.5f,  0.5f);  // Front-right
        // Draw Bottom face (y negative)
        glNormal3f(0,-1,0);               // Normal pointing down
        glTexCoord2f(1,1); glVertex3f(-0.5f,-0.5f,  0.5f);  // Front-left bottom
        glTexCoord2f(0,1); glVertex3f( 0.5f,-0.5f,  0.5f);  // Front-right bottom
        glTexCoord2f(0,0); glVertex3f( 0.5f,-0.5f, -0.5f);  // Back-right bottom
        glTexCoord2f(1,0); glVertex3f(-0.5f,-0.5f, -0.5f);  // Back-left bottom
        // Draw Right face (x positive)
        glNormal3f(1,0,0);                // Normal pointing right
        glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f, -0.5f); // Back-bottom-right
        glTexCoord2f(1,1); glVertex3f( 0.5f,  0.5f, -0.5f); // Back-top-right
        glTexCoord2f(0,1); glVertex3f( 0.5f,  0.5f,  0.5f); // Front-top-right
        glTexCoord2f(0,0); glVertex3f( 0.5f, -0.5f,  0.5f); // Front-bottom-right
        // Draw Left face (x negative)
        glNormal3f(-1,0,0);               // Normal pointing left
        glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f, -0.5f); // Back-bottom-left
        glTexCoord2f(1,0); glVertex3f(-0.5f, -0.5f,  0.5f); // Front-bottom-left
        glTexCoord2f(1,1); glVertex3f(-0.5f,  0.5f,  0.5f); // Front-top-left
        glTexCoord2f(0,1); glVertex3f(-0.5f,  0.5f, -0.5f); // Back-top-left
    glEnd();                                // Finish drawing cube
}

// =========================================================
// onReshape (GLUT reshape callback)
// ---------------------------------------------------------
// This function is called when the window is resized.
// It updates the viewport to match the new size and sets
// a new perspective projection matrix using gluPerspective.
// =========================================================
static void onReshape(int w, int h) {
    glViewport(0, 0, w, h);             // Set viewport to cover the whole window

    glMatrixMode(GL_PROJECTION);        // Switch to the projection matrix
    glLoadIdentity();                   // Reset the projection matrix to identity

    // Set a perspective projection:
    //  - FOV = 45 degrees
    //  - aspect ratio = w/h
    //  - near plane = 0.1
    //  - far plane  = 500
    gluPerspective(45.0f, (float)w / (float)h, 0.1f, 500.0f); // Set perspective projection
}

// =============== Rendering function ===============
// =========================================================
// onRender (GLUT display callback)
// ---------------------------------------------------------
// This function draws one frame of the scene.
// It clears the screen, sets the camera view (gluLookAt),
// draws the skybox (without lighting), and then draws the
// current model in the center with lighting.
// =========================================================

static void onRender() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Clear color and depth buffers

    glMatrixMode(GL_MODELVIEW);         // Use the model-view matrix
    glLoadIdentity();                   // Reset model-view matrix to identity

    // Set the camera position and direction using gluLookAt
    gluLookAt(camX, camY, camZ,         // Camera position
              lookX, lookY, lookZ,      // Look-at target point
              0.0, 1.0, 0.0);           // Up direction (Y-axis)

    // Set polygon mode: wireframe or solid fill depending on wire_mode
    glPolygonMode(GL_FRONT_AND_BACK, wire_mode ? GL_LINE : GL_FILL); // Toggle wireframe/fill mode

    // -------- Draw skybox --------
    glDisable(GL_LIGHTING);             // Turn off lighting so skybox is always bright
    glDisable(GL_CULL_FACE);            // Draw both sides of each skybox quad
    glPushMatrix();                     // Save current model-view matrix

    glRotatef(0,0,0,1);                 // Placeholder rotation (does nothing here)
    glRotatef(spinSkyX, 1, 0, 0);       // Rotate skybox around X-axis according to spinSkyX
    glRotatef(spinSkyY, 0, 1, 0);       // Rotate skybox around Y-axis according to spinSkyY

    glScalef(10,10,10);                 // Scale skybox up so it surrounds the camera

    glColor3f(1.0,1.0,1.0);             // Set color to white so textures show original color
    for (int i = 0; i < 6; ++i) {       // Loop through all 6 skybox faces
        gSky[i].draw();                 // Draw each face
    }
    glPopMatrix();                      // Restore previous model-view matrix

   //glEnable(GL_CULL_FACE);           // <- comment this out for now
    glDisable(GL_CULL_FACE);            // No face culling, draw both sides of polygons
    glEnable(GL_LIGHTING);              // Turn lighting back on for models


    glPushMatrix();                     // Save current model-view matrix for model
    // Apply common rotation for all models (center object)
    glRotatef(spinModelX, 1, 0, 0);     // Rotate model around X-axis
    glRotatef(spinModelY, 0, 1, 0);     // Rotate model around Y-axis

    if (gCurrentModel == 2) {           // If current model is index 2 (trunk)
        // Move and scale trunk model
        glTranslatef(0.0f, -2.0f, 0.0f); // Move trunk downward
        glScalef(0.5f, 0.5f, 0.5f);      // Scale trunk to half size
    }
    else if (gCurrentModel == 1) {      // If current model is index 1 (bunny)
        // Bunny is very large in the original OBJ file → scale down a lot
        glScalef(0.01f, 0.01f, 0.01f);   // Scale bunny down
        glTranslatef(0.0f, -10.0f, 0.0f); // Move bunny down so it sits on the "ground"
    }
    else {
        // For cube or other models, keep the scale as 1
        glScalef(1.0f, 1.0f, 1.0f);
    }

    // Draw the currently selected model from gModels
    drawModel(gModels[gCurrentModel]);
    glPopMatrix();                      // Restore model-view matrix for other objects

    glutSwapBuffers();                  // Swap front and back buffers (double buffering)
}



// =============== Keyboard Input (ASCII keys) ===============
// =========================================================
// onAsciiKey (GLUT keyboard callback for ASCII keys)
// ---------------------------------------------------------
// This function handles keyboard input for keys like letters,
// numbers, and ESC. It changes camera position, skybox rotation,
// resets camera, and exits the program based on which key is pressed.
// =========================================================
static void onAsciiKey(unsigned char key, int, int) {
    std::cout << key << "\n";           // Print the pressed key to the console
    switch (key) {
        case 27: case 'q': exit(0); break; // If ESC (27) or 'q' is pressed → exit program

        // ---- Rotate SKYBOX with W A S D ----
        case 'w': spinSkyX -= 5.0f; break; // Rotate skybox up (look up)
        case 's': spinSkyX += 5.0f; break; // Rotate skybox down (look down)
        case 'a': spinSkyY -= 5.0f; break; // Rotate skybox left (look left)
        case 'd': spinSkyY += 5.0f; break; // Rotate skybox right (look right)

        // Move camera left/right/up/down while keeping look point in sync
        case 'j': camX -= 0.5f; lookX -= 0.5f; break; // Move camera left
        case 'l': camX += 0.5f; lookX += 0.5f; break; // Move camera right
        case 'i': camY += 0.5f; lookY += 0.5f; break; // Move camera up
        case 'k': camY -= 0.5f; lookY -= 0.5f; break; // Move camera down

        // Zoom camera in and out along Z axis
        case 'z': camZ -= 0.5f; lookZ -= 0.5f; break; // Zoom in
        case 'x': camZ += 0.5f; lookZ += 0.5f; break; // Zoom out

        // Reset camera only to default position and look-at point
        case 'o':
            camX=0.0f; camY=5.0f; camZ=10.0f; // Reset camera position
            lookX=lookY=lookZ=0.0f;           // Reset look-at point to origin
            break;

        // Reset everything: camera, model rotation, and skybox rotation
        case ' ':
            camX=0.0f; camY=5.0f; camZ=10.0f; // Camera position
            lookX=lookY=lookZ=0.0f;           // Look-at point
            spinModelX=spinModelY=0.0f;       // Model rotation reset
            spinSkyX=spinSkyY=0.0f;           // Skybox rotation reset
            break;
    }

    glutPostRedisplay();  // Ask GLUT to redraw the scene after key press
}

// =============== Special Keys (Arrow keys) ===============
// =========================================================
// onSpecialKey (GLUT keyboard callback for special keys)
// ---------------------------------------------------------
// This function handles special keys such as arrow keys.
// It rotates the model around X or Y axis when the arrow
// keys are pressed, then requests a redraw.
// =========================================================
static void onSpecialKey(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_UP:    spinModelX -= 5.0f; break;  // Rotate model up (around X axis)
        case GLUT_KEY_DOWN:  spinModelX += 5.0f; break;  // Rotate model down
        case GLUT_KEY_LEFT:  spinModelY -= 5.0f; break;  // Rotate model left (around Y axis)
        case GLUT_KEY_RIGHT: spinModelY += 5.0f; break;  // Rotate model right
    }
    glutPostRedisplay();  // Ask GLUT to redraw with updated rotation
}

// =============== Mouse Input ===============
// =========================================================
// onMouse (GLUT mouse callback)
// ---------------------------------------------------------
// This function is called when mouse buttons are pressed or released.
// Here, a left mouse button click cycles through the loaded models
// in gModels, changing gCurrentModel.
// =========================================================
static void onMouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) { // Check left-click press
        if (gModelCount > 0) {                              // Only if we have loaded models
            gCurrentModel = (gCurrentModel + 1) % gModelCount; // Go to next model (wrap around)
            std::cout << "Switched to model index: " << gCurrentModel << "\n"; // Print index
        }
    }
}

// =============== Idle Function (runs when nothing else happens) ===============
// =========================================================
// onIdle (GLUT idle callback)
// ---------------------------------------------------------
// This function runs when GLUT is idle (no other events).
// It simply asks GLUT to redraw the scene again, which can
// be used to create continuous animation.
// =========================================================
static void onIdle() {
    glutPostRedisplay(); // Continuously ask GLUT to redraw to animate
}


//=========================================================================================

// =========================================================
// generateCylTexcoords
// ---------------------------------------------------------
// This function creates cylindrical texture coordinates for
// a vertical trunk-shaped model. It computes u from the angle
// around the Y-axis using atan2, and v from the vertical
// position between minY and maxY. Then it assigns texcoord
// indices to match vertex indices, so each vertex has a UV.
// =========================================================
static void generateCylTexcoords(Model& m) {
    if (m.vertices.empty()) return;       // If no vertices, do nothing

    // --- find min and max Y (height) ---
    float minY = m.vertices[0].y;         // Start minY with first vertex y
    float maxY = m.vertices[0].y;         // Start maxY with first vertex y
    for (size_t i = 1; i < m.vertices.size(); ++i) { // Loop all other vertices
        float y = m.vertices[i].y;        // Current vertex y
        if (y < minY) minY = y;           // Update minY
        if (y > maxY) maxY = y;           // Update maxY
    }
    float height = maxY - minY;           // Total height of model
    if (height == 0.0f) height = 1.0f;    // Avoid division by zero if flat

    // --- create one texcoord per vertex ---
    m.texcoords.resize(m.vertices.size()); // Make texcoords array same size as vertices
    for (size_t i = 0; i < m.vertices.size(); ++i) {
        const Vec3& v = m.vertices[i];    // Get vertex position

        // angle around Y axis
        float angle = atan2f(v.z, v.x);   // Angle in range [-pi, pi]
        float u = (angle + 3.14159265f) / (2.0f * 3.14159265f); // Map angle to [0, 1]

        // vertical position
        float vv = (v.y - minY) / height; // Map y position to [0, 1]

        m.texcoords[i] = Vec2(u, vv);     // Store texture coordinate for this vertex
    }

    // --- link triangles to these texcoords ---
    for (size_t t = 0; t < m.tris.size(); ++t) {
        Triangle& tri = m.tris[t];        // Reference to triangle
        for (int k = 0; k < 3; ++k) {
            tri.i[k].vt = tri.i[k].v;     // Make texture index equal to vertex index
        }
    }

    m.hasTexCoords = true;                // Mark that model now has texture coordinates

    // debug info
    std::cout << "Cylindrical UVs generated. texcoords: "
              << m.texcoords.size() << "\n"; // Print number of texcoords
}

// =========================================================
// generateNormals
// ---------------------------------------------------------
// This function generates per-vertex normals for a model if
// it does not already have normals. For each triangle,
// it computes the face normal using cross product of edges,
// adds it to each vertex normal, and finally normalizes
// all vertex normals to unit length.
// =========================================================
static void generateNormals(Model& m) {
    if (m.vertices.empty() || m.tris.empty()) return; // Need vertices and triangles
    if (!m.normals.empty()) return;  // If normals already exist, do nothing

    // one normal per vertex, start with (0,0,0)
    m.normals.assign(m.vertices.size(), Vec3(0,0,0));

    // accumulate face normals
    for (size_t t = 0; t < m.tris.size(); ++t) {
        Triangle& tri = m.tris[t];    // Reference to triangle
        int i0 = tri.i[0].v;          // Vertex index 0
        int i1 = tri.i[1].v;          // Vertex index 1
        int i2 = tri.i[2].v;          // Vertex index 2

        const Vec3& v0 = m.vertices[i0]; // Vertex position 0
        const Vec3& v1 = m.vertices[i1]; // Vertex position 1
        const Vec3& v2 = m.vertices[i2]; // Vertex position 2

        // edge vectors: v1 - v0 and v2 - v0
        Vec3 e1(v1.x - v0.x, v1.y - v0.y, v1.z - v0.z);
        Vec3 e2(v2.x - v0.x, v2.y - v0.y, v2.z - v0.z);

        // face normal = e1 x e2 (cross product)
        Vec3 n(
            e1.y*e2.z - e1.z*e2.y,
            e1.z*e2.x - e1.x*e2.z,
            e1.x*e2.y - e1.y*e2.x
        );

        // add face normal to each vertex normal
        m.normals[i0].x += n.x; m.normals[i0].y += n.y; m.normals[i0].z += n.z;
        m.normals[i1].x += n.x; m.normals[i1].y += n.y; m.normals[i1].z += n.z;
        m.normals[i2].x += n.x; m.normals[i2].y += n.y; m.normals[i2].z += n.z;
    }

    // normalize all vertex normals to length 1
    for (size_t i = 0; i < m.normals.size(); ++i) {
        Vec3& n = m.normals[i];      // Reference to current normal
        float len = sqrtf(n.x*n.x + n.y*n.y + n.z*n.z); // Compute length
        if (len > 1e-6f) {           // Avoid division by zero
            n.x /= len;              // Normalize x
            n.y /= len;              // Normalize y
            n.z /= len;              // Normalize z
        }
    }

    // Tell all triangles to use vn = v (normal index same as vertex index)
    for (size_t t = 0; t < m.tris.size(); ++t) {
        Triangle& tri = m.tris[t];   // Reference to triangle
        for (int k = 0; k < 3; ++k) {
            tri.i[k].vn = tri.i[k].v; // Assign vn index to match vertex index
        }
    }
}


// =============== OpenGL Initialization Function ===============
// =========================================================
// setupGL
// ---------------------------------------------------------
// This function sets up general OpenGL state: enabling depth
// testing, lighting, material properties, loading textures,
// and building the skybox and 3D models (cube, bunny, trunk).
// It is called once in main() after the window is created.
// =========================================================
static void setupGL() {
    glEnable(GL_NORMALIZE);              // Normalize normals automatically for correct lighting
    glEnable(GL_COLOR_MATERIAL);         // Allow glColor to affect material colors
    glEnable(GL_DEPTH_TEST);             // Enable depth test so nearer objects hide farther ones

 //   glEnable(GL_MULTISAMPLE);            // Enable multi-sampling (anti-aliasing) (currently commented)

    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // Request best quality perspective correction
    glShadeModel(GL_SMOOTH);             // Use smooth shading (Gouraud) for color transitions

    // ---- Set up lighting ----
    glLightfv(GL_LIGHT0, GL_AMBIENT,  gLightAmb);  // Set ambient part of light 0
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  gLightDif);  // Set diffuse part of light 0
    glLightfv(GL_LIGHT0, GL_SPECULAR, gLightSpec); // Set specular part of light 0
    glLightfv(GL_LIGHT0, GL_POSITION, gLightPos);  // Set position/direction of light 0

    // ---- Set up material ----
    glMaterialfv(GL_FRONT, GL_AMBIENT,   gMatAmb);    // Set material ambient color
    glMaterialfv(GL_FRONT, GL_DIFFUSE,   gMatDif);    // Set material diffuse color
    glMaterialfv(GL_FRONT, GL_SPECULAR,  gMatSpec);   // Set material specular color
    glMaterialfv(GL_FRONT, GL_SHININESS, gMatShiny);  // Set material shininess

    glEnable(GL_LIGHT0);                 // Enable light source 0
    glEnable(GL_LIGHTING);               // Turn on lighting system globally

    // ---- Load textures ----
    GLuint skyTexture = loadTexture2D("images/skybox.png"); // Load skybox texture (atlas with many faces)
    texCube           = loadTexture2D("images/model0.jpg"); // Load cube texture

    // ---- Build 6 skybox faces from texture atlas ----
    Vec3 q[4];                           // Temporary array of 4 vertices for each face
    float du = 1.0f/4.0f;                // Width fraction (texture has 4 columns)
    float dv = 1.0f/3.0f;                // Height fraction (texture has 3 rows)

    // Front face (use second column, second row)
    q[0]=Vec3(-1, 1, 1); q[1]=Vec3( 1, 1, 1); q[2]=Vec3( 1,-1, 1); q[3]=Vec3(-1,-1, 1);
    gSky[0].setup(skyTexture, q, du*1, du*2, dv*1, dv*2);

    // Back face (use fourth to third column, second row, flipped)
    q[0]=Vec3( 1, 1,-1); q[1]=Vec3(-1, 1,-1); q[2]=Vec3(-1,-1,-1); q[3]=Vec3( 1,-1,-1);
    gSky[1].setup(skyTexture, q, du*4, du*3, dv*1, dv*2);

    // Top face (first to second column, first row)
    q[0]=Vec3(-1, 1,-1); q[1]=Vec3( 1, 1,-1); q[2]=Vec3( 1, 1, 1); q[3]=Vec3(-1, 1, 1);
    gSky[2].setup(skyTexture, q, du*1, du*2, dv*0, dv*1);

    // Bottom face (first to second column, third row)
    q[0]=Vec3(-1,-1, 1); q[1]=Vec3( 1,-1, 1); q[2]=Vec3( 1,-1,-1); q[3]=Vec3(-1,-1,-1);
    gSky[3].setup(skyTexture, q, du*1, du*2, dv*2, dv*3);

    // Left face (first column, second row)
    q[0]=Vec3(-1, 1,-1); q[1]=Vec3(-1, 1, 1); q[2]=Vec3(-1,-1, 1); q[3]=Vec3(-1,-1,-1);
    gSky[4].setup(skyTexture, q, du*0, du*1, dv*1, dv*2);

    // Right face (third column, second row)
    q[0]=Vec3( 1, 1, 1); q[1]=Vec3( 1, 1,-1); q[2]=Vec3( 1,-1,-1); q[3]=Vec3( 1,-1, 1);
    gSky[5].setup(skyTexture, q, du*2, du*3, dv*1, dv*2);


    // ---- Load OBJ models for center object ----
    gModelCount = 0;                     // Start with zero models

    // index 0: cube model
    if (loadOBJ("models/cube.obj", gModels[gModelCount])) { // Try to load cube.obj
        gModels[gModelCount].texture = loadTexture2D("images/model0.jpg"); // Assign cube texture
        std::cout << "Loaded cube at index: " << gModelCount << "\n";      // Print index
        ++gModelCount;                                                      // Increase model count
    }

    // index 1: bunny model
    if (loadOBJ("models/bunny.obj", gModels[gModelCount])) { // Try to load bunny.obj
        // generate normals if missing
        generateNormals(gModels[gModelCount]);               // Ensure bunny has normals

        // bunny texture
        gModels[gModelCount].texture = loadTexture2D("images/bunny.jpg"); // Load bunny texture
        std::cout << "Loaded bunny at index: " << gModelCount << "\n";    // Print index
        ++gModelCount;                                                    // Increase model count
    }

    // index 2: trunk model
    if (loadOBJ("models/trunk.obj", gModels[gModelCount])) { // Try to load trunk.obj
        std::cout << "Loaded trunk at index: " << gModelCount << "\n";    // Print index

        generateCylTexcoords(gModels[gModelCount]);         // Generate cylindrical UVs for trunk
        gModels[gModelCount].texture = loadTexture2D("images/model3.jpg"); // Load trunk texture

        std::cout << "Trunk tex id = " << gModels[gModelCount].texture
                  << "  texcoords = " << gModels[gModelCount].texcoords.size()
                  << "\n";                                  // Print texture and texcoord info

        ++gModelCount;                                      // Increase model count
    }


}

// --- forward declarations of callbacks ---
// (These were already declared above, this comment line does not change them)


// =============== Main function ===============
// =========================================================
// main
// ---------------------------------------------------------
// This is the entry point of the program. It initializes GLUT,
// creates a window, sets display mode and callbacks, calls
// setupGL() to configure OpenGL and load models/textures,
// and finally enters the GLUT main loop.
// =========================================================
int main(int argc, char** argv) {
    glutInit(&argc, argv);                                   // Initialize GLUT with command-line arguments
    glutInitWindowSize(1920, 1080);                          // Set initial window size (width, height)
    glutInitWindowPosition(10, 10);                          // Set initial window position on screen

    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH | GLUT_MULTISAMPLE); // Set display mode (color, double buffer, depth, multisample)

    glutCreateWindow("GLUT Shapes (Skybox + Cube)");          // Create the window with a title
    glutFullScreen();                                         // Switch to full-screen mode

    setupGL();                                                // Initialize OpenGL states and load scene data

    // Register GLUT callback functions for events
    glutReshapeFunc(onReshape);                               // Called when window is resized
    glutDisplayFunc(onRender);                                // Called when the window needs to be redrawn
    glutKeyboardFunc(onAsciiKey);                             // Called when an ASCII key is pressed
    glutSpecialFunc(onSpecialKey);                            // Called when a special key (arrows) is pressed
    glutMouseFunc(onMouse);                                   // Called for mouse button events
    glutIdleFunc(onIdle);                                     // Called when GLUT is idle (no events)

    glutMainLoop();                                           // Enter GLUT event processing loop (never returns)
    return EXIT_SUCCESS;                                      // Program ends (this line is never reached normally)
}
