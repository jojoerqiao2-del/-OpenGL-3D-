#include <GL/glut.h>
#include <cmath>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Global variables
float rotateX = 20.0f, rotateY = -30.0f;
float zoom = -10.0f;
int lastX, lastY;
bool isDragging = false;

float lidAngle = 0.0f;
bool lidOpening = false;
bool lidClosing = false;

bool ledGreen = false;
bool isPillTaken = false;
int pillTimer = 0;
int lastTime = 0;

float buttonDepth = 0.0f;
bool isButtonPressed = false;
int buttonTimer = 0;

GLuint texturePillReminder;
GLuint texturePillTaken;
GLuint textureBoxBody;
GLuint textureLidSurface;
GLuint texturePillSlot;



// Load the PNG texture file and return the OpenGL texture ID
GLuint loadTexture(const char* filename) {
    int width, height, nrChannels;
    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
                 format, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return texID;
}


// Set the material type
enum MaterialType { MAT_PLASTIC, MAT_METAL, MAT_GLASS, MAT_SCREEN, MAT_DULL };

void setMaterialType(MaterialType type, float r, float g, float b, float alpha) {
    GLfloat ambient[4], diffuse[4], specular[4];
    GLfloat shininess;

    switch (type) {
        case MAT_PLASTIC:
            ambient[0] = r * 0.25f; ambient[1] = g * 0.25f; ambient[2] = b * 0.25f;
            diffuse[0] = r;         diffuse[1] = g;         diffuse[2] = b;
            specular[0] = 0.1f;     specular[1] = 0.1f;     specular[2] = 0.1f;
            shininess = 15.0f;
            break;
        case MAT_METAL:
            ambient[0] = r * 0.3f; ambient[1] = g * 0.3f; ambient[2] = b * 0.3f;
            diffuse[0] = r; diffuse[1] = g; diffuse[2] = b;
            specular[0] = 0.7f; specular[1] = 0.7f; specular[2] = 0.7f;
            shininess = 80.0f;
            break;
        case MAT_GLASS:
            ambient[0] = r * 0.05f; ambient[1] = g * 0.05f; ambient[2] = b * 0.05f;
            diffuse[0] = r * 0.5f;  diffuse[1] = g * 0.5f;  diffuse[2] = b * 0.5f;
            specular[0] = 1.2f;     specular[1] = 1.2f;     specular[2] = 1.2f;
            shininess = 150.0f;
            break;
        case MAT_SCREEN:
            ambient[0] = r * 0.2f; ambient[1] = g * 0.2f; ambient[2] = b * 0.2f;
            diffuse[0] = r * 0.7f; diffuse[1] = g * 0.7f; diffuse[2] = b * 0.7f;
            specular[0] = 0.9f; specular[1] = 0.9f; specular[2] = 0.9f;
            shininess = 96.0f;
            break;
        case MAT_DULL:
        default:
            ambient[0] = r * 0.3f; ambient[1] = g * 0.3f; ambient[2] = b * 0.3f;
            diffuse[0] = r; diffuse[1] = g; diffuse[2] = b;
            specular[0] = 0.1f; specular[1] = 0.1f; specular[2] = 0.1f;
            shininess = 10.0f;
            break;
    }

    ambient[3] = diffuse[3] = specular[3] = alpha;

    // Set OpenGL material properties
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}


// Initialization
void init() {
    glClearColor(0.8, 0.9, 1.0, 1.0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHT0);                      // Enable lighting
    GLfloat light0_pos[]  = { 0.0f, 5.0f, 8.0f, 0.0f };     // Light direction
    GLfloat light0_diff[] = { 1.2f, 1.2f, 1.2f, 1.0f };     // Scattered light
    GLfloat light0_spec[] = { 0.7f, 0.7f, 0.7f, 1.0f };     // Specular light
    GLfloat light0_amb[]  = { 0.25f, 0.25f, 0.25f, 1.0f };  //Specular light
    glLightfv(GL_LIGHT0, GL_POSITION, light0_pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  light0_diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_spec);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  light0_amb);

    GLfloat globalAmbient[] = { 0.6f, 0.6f, 0.6f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient); // Global ambient light

    // Set the projection mode to perspective projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(35.0, 800.0 / 600.0, 1.0, 50.0);
    glMatrixMode(GL_MODELVIEW);

    // Load all texture resources
    texturePillReminder = loadTexture("pill_reminder.png");
    texturePillTaken    = loadTexture("pill_taken.png");
    textureBoxBody      = loadTexture("box_texture.png");
    textureLidSurface   = loadTexture("lid_texture.png");
    texturePillSlot     = loadTexture("pill_slot_texture.png");
}


// Draw a cube
void drawBox(float w, float h, float d) {
    glPushMatrix();
    glScalef(w, h, d);
    glutSolidCube(1.0);
    glPopMatrix();
}


// Draw a cylinder with upper and lower caps
void drawCylinder(float radius, float height) {
    GLUquadric* quad = gluNewQuadric();
    // Draw the main cylinder
    gluCylinder(quad, radius, radius, height, 32, 1);
    // Draw the bottom cover
    glPushMatrix();
    glRotatef(180, 1, 0, 0);
    gluDisk(quad, 0, radius, 32, 1);
    glPopMatrix();
    // Draw the cover
    glPushMatrix();
    glTranslatef(0, 0, height);
    gluDisk(quad, 0, radius, 32, 1);
    glPopMatrix();
    gluDeleteQuadric(quad);
}


// Draw a cube box with texture
void drawTexturedBox(float w, float h, float d, GLuint textureID) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureID);

    float x = w / 2.0f, y = h / 2.0f, z = d / 2.0f; // Half edge size is used for vertex positioning

    glBegin(GL_QUADS);

   // Top surface
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(-x, y, -z);
    glTexCoord2f(1, 0); glVertex3f(x, y, -z);
    glTexCoord2f(1, 1); glVertex3f(x, y, z);
    glTexCoord2f(0, 1); glVertex3f(-x, y, z);

   // Bottom
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0); glVertex3f(-x, -y, z);
    glTexCoord2f(1, 0); glVertex3f(x, -y, z);
    glTexCoord2f(1, 1); glVertex3f(x, -y, -z);
    glTexCoord2f(0, 1); glVertex3f(-x, -y, -z);

    // Front
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(-x, -y, z);
    glTexCoord2f(1, 0); glVertex3f(x, -y, z);
    glTexCoord2f(1, 1); glVertex3f(x, y, z);
    glTexCoord2f(0, 1); glVertex3f(-x, y, z);

    // later
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0); glVertex3f(x, -y, -z);
    glTexCoord2f(1, 0); glVertex3f(-x, -y, -z);
    glTexCoord2f(1, 1); glVertex3f(-x, y, -z);
    glTexCoord2f(0, 1); glVertex3f(x, y, -z);

    // Left
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(-x, -y, -z);
    glTexCoord2f(1, 0); glVertex3f(-x, -y, z);
    glTexCoord2f(1, 1); glVertex3f(-x, y, z);
    glTexCoord2f(0, 1); glVertex3f(-x, y, -z);

    // Right
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(x, -y, z);
    glTexCoord2f(1, 0); glVertex3f(x, -y, -z);
    glTexCoord2f(1, 1); glVertex3f(x, y, -z);
    glTexCoord2f(0, 1); glVertex3f(x, y, z);

    glEnd();
    glDisable(GL_TEXTURE_2D);
}



// Draw text on the screen
void drawString(float x, float y, const char* str, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    while (*str) {
        glutBitmapCharacter(font, *str);
        ++str;
    }
}


//Draw the lid
void drawLid() {
    glPushMatrix();

    glTranslatef(0, 0.62f, -1.0f);
    glRotatef(-lidAngle, 1, 0, 0);
    glTranslatef(0, 0.08f, 1.0f);

    // Lid size parameters
    float lidW = 3.0f;
    float lidD = 2.0f;
    float centerH = 0.04f;
    float rimH = 0.16f;
    float rimT = 0.15f;

    // Central panel
    setMaterialType(MAT_PLASTIC, 0.9f, 0.9f, 0.9f, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, -0.01f, 0.0f);
    drawTexturedBox(lidW - 2 * rimT, centerH, lidD - 2 * rimT, textureLidSurface);
    glPopMatrix();

    // Four-sided border
    float frameYOffset = rimH / 2 - centerH / 2 - 0.13f;

    glPushMatrix();
    glTranslatef(-1.5f + rimT / 2, frameYOffset, 0.0f);
    drawTexturedBox(rimT, rimH, lidD, textureLidSurface);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(1.5f - rimT / 2, frameYOffset, 0.0f);
    drawTexturedBox(rimT, rimH, lidD, textureLidSurface);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, frameYOffset, -1.0f + rimT / 2);
    drawTexturedBox(lidW - 2 * rimT, rimH, rimT, textureLidSurface);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, frameYOffset, 1.0f - rimT / 2);
    drawTexturedBox(lidW - 2 * rimT, rimH, rimT, textureLidSurface);
    glPopMatrix();

    // Medication reminder sticker (displayed according to status)
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, isPillTaken ? texturePillTaken : texturePillReminder);

    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.1f, 0.021f, -0.55f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(1.1f, 0.021f, -0.55f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.1f, 0.021f, 0.55f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.1f, 0.021f, 0.55f);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    // glass cover
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setMaterialType(MAT_GLASS, 0.7f, 0.9f, 1.0f, 0.3f);

    glPushMatrix();
    glTranslatef(0.0f, 0.025f, 0.0f);
    drawBox(2.25f, 0.005f, 1.15f);
    glPopMatrix();
    glDisable(GL_BLEND);

    // Draw three metal hinge columns
    setMaterialType(MAT_METAL, 0.6f, 0.6f, 0.6f, 1.0f);
    float hingeX[] = { -1.3f, 0.0f, 1.3f };
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(hingeX[i], -0.08f, -1.0f);
        glRotatef(90, 1, 0, 0);
        drawCylinder(0.05f, 0.15f);
        glPopMatrix();
    }

    glPopMatrix();
}


//Draw a box
void drawSmartPillBox() {
    float shellT = 0.1f;

    // Draw the outer shell of the medicine box
    setMaterialType(MAT_PLASTIC, 0.8f, 0.8f, 0.8f, 1.0f);

    // Bottom surface
    glPushMatrix();
    glTranslatef(0.0f, -0.45f, 0.0f);
    drawTexturedBox(3.0f, shellT, 2.0f, textureBoxBody);
    glPopMatrix();

    // Left side
    glPushMatrix();
    glTranslatef(-1.5f + shellT / 2, 0.05f, 0.0f);
    drawTexturedBox(shellT, 1.0f, 2.0f, textureBoxBody);
    glPopMatrix();

    // Right side
    glPushMatrix();
    glTranslatef(1.5f - shellT / 2, 0.05f, 0.0f);
    drawTexturedBox(shellT, 1.0f, 2.0f, textureBoxBody);
    glPopMatrix();

    // Rear side
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, -1.0f + shellT / 2);
    drawTexturedBox(3.0f, 1.0f, shellT, textureBoxBody);
    glPopMatrix();

    // Front side
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 1.0f - shellT / 2);
    drawTexturedBox(3.0f, 1.0f, shellT, textureBoxBody);
    glPopMatrix();

    //  Internal medicine shelf floor
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    drawTexturedBox(2.6f, 0.02f, 1.6f, texturePillSlot);
    glPopMatrix();

    //  Medicine shelf boundary wall
    float wallH = 0.5f, wallT = 0.08f, wallZ = 1.6f, wallX = 2.6f;

    // Left wall
    glPushMatrix();
    glTranslatef(-1.3f, wallH / 2 + 0.01f, 0.0f);
    drawTexturedBox(wallT, wallH, wallZ, texturePillSlot);
    glPopMatrix();

    // Right wall
    glPushMatrix();
    glTranslatef(1.3f, wallH / 2 + 0.01f, 0.0f);
    drawTexturedBox(wallT, wallH, wallZ, texturePillSlot);
    glPopMatrix();

    // Back wall
    glPushMatrix();
    glTranslatef(0.0f, wallH / 2 + 0.01f, -0.8f);
    drawTexturedBox(wallX, wallH, wallT, texturePillSlot);
    glPopMatrix();

    // Front wall
    glPushMatrix();
    glTranslatef(0.0f, wallH / 2 + 0.01f, 0.8f);
    drawTexturedBox(wallX, wallH, wallT, texturePillSlot);
    glPopMatrix();

    // Partition wall in the middle of the medicine compartment
    int numSlots = 4;
    float slotWidth = 2.6f / numSlots;
    setMaterialType(MAT_DULL, 0.7f, 0.7f, 0.7f, 1.0f);

    for (int i = 1; i < numSlots; ++i) {
        float xPos = -1.3f + slotWidth * i;
        glPushMatrix();
        glTranslatef(xPos, 0.26f, 0.0f);
        drawTexturedBox(0.08f, wallH + 0.02f, 1.5f, texturePillSlot);
        glPopMatrix();
    }

    // Upper cover frame groove
    float frameH = 0.08f;
    float frameT = 0.115f;

    glPushMatrix(); glTranslatef(0.0f, 0.52f, -0.85f);
    drawTexturedBox(2.82f, frameH, frameT, texturePillSlot);
    glPopMatrix();

    glPushMatrix(); glTranslatef(0.0f, 0.52f, 0.85f);
    drawTexturedBox(2.82f, frameH, frameT, texturePillSlot);
    glPopMatrix();

    glPushMatrix(); glTranslatef(-1.35f, 0.52f, 0.0f);
    drawTexturedBox(frameT, frameH, 1.6f, texturePillSlot);
    glPopMatrix();

    glPushMatrix(); glTranslatef(1.35f, 0.52f, 0.0f);
    drawTexturedBox(frameT, frameH, 1.6f, texturePillSlot);
    glPopMatrix();

    //Draw the lid
    drawLid();

    // Display area
    setMaterialType(MAT_DULL, 0.08f, 0.08f, 0.08f, 1.0f);
    // Black border
    glPushMatrix();
    glTranslatef(0.7f, -0.1f, 1.005f);
    drawBox(1.05f, 0.43f, 0.001f);
    glPopMatrix();

    // Gray screen surface
    setMaterialType(MAT_SCREEN, 0.15f, 0.15f, 0.15f, 1.0f);
    glPushMatrix();
    glTranslatef(0.7f, -0.1f, 1.01f);
    drawBox(1.0f, 0.4f, 0.001f);
    glPopMatrix();

    // Battery indicator light
    int batteryLevel = 5;
    float gap = 0.02f, cellW = 0.11f, cellH = 0.16f;
    float baseX = 0.38f, baseY = -0.03f;

    for (int i = 0; i < 5; ++i) {
        float x1 = baseX + i * (cellW + gap);
        float x2 = x1 + cellW;
        float y1 = baseY;
        float y2 = y1 - cellH;

        // Outer border
        setMaterialType(MAT_DULL, 0.4f, 0.4f, 0.4f, 1.0f);
        glBegin(GL_QUADS);
        glVertex3f(x1, y1, 1.02f); glVertex3f(x2, y1, 1.02f);
        glVertex3f(x2, y2, 1.02f); glVertex3f(x1, y2, 1.02f);
        glEnd();

        // Internal green battery compartment
        if (i < batteryLevel) {
            setMaterialType(MAT_SCREEN, 0.0f, 0.9f, 0.0f, 1.0f);
            float inset = 0.01f;
            glBegin(GL_QUADS);
            glVertex3f(x1 + inset, y1 - inset, 1.025f);
            glVertex3f(x2 - inset, y1 - inset, 1.025f);
            glVertex3f(x2 - inset, y2 + inset, 1.025f);
            glVertex3f(x1 + inset, y2 + inset, 1.025f);
            glEnd();
        }
    }

    // Glass cover
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setMaterialType(MAT_GLASS, 0.7f, 0.9f, 1.0f, 0.3f);
    glPushMatrix();
    glTranslatef(0.7f, -0.1f, 1.01f);
    drawBox(1.05f, 0.43f, 0.015f);
    glPopMatrix();
    glDisable(GL_BLEND);

     // Button
    setMaterialType(MAT_METAL, 0.3f, 0.3f, 0.3f, 1.0f);
    glPushMatrix();
    glTranslatef(-0.8f, -0.10f, 1.01f - buttonDepth);
    drawCylinder(0.22f, 0.045f);
    glPopMatrix();

    setMaterialType(MAT_METAL, 0.6f, 0.6f, 0.6f, 1.0f);
    glPushMatrix();
    glTranslatef(-0.8f, -0.10f, 1.04f - buttonDepth);
    drawCylinder(0.18f, 0.056f);
    glPopMatrix();

    // LED status indicator
    glPushMatrix();
    glTranslatef(-0.2f, -0.1f, 1.0f);
    glRotatef(-90, 1, 0, 0);
    glScalef(1.0f, 0.5f, 1.0f);
    if (ledGreen)
        setMaterialType(MAT_GLASS, 0.0f, 1.0f, 0.0f, 1.0f);
    else
        setMaterialType(MAT_GLASS, 1.0f, 0.0f, 0.0f, 1.0f);
    glutSolidSphere(0.07, 20, 20);
    glPopMatrix();

    // Metal hinges
    setMaterialType(MAT_METAL, 0.3f, 0.3f, 0.3f, 1.0f);
    float hingePos[] = { -1.3f, 0.0f, 1.3f };
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(hingePos[i], 0.65f, -0.98f);
        glRotatef(90, 1, 0, 0);
        drawCylinder(0.05f, 0.2f);
        glPopMatrix();
    }
}


void updateScene() {
    float lidSpeed = 0.12f;

    // Lid switch animation control
    if (lidOpening && lidAngle < 60.0f) {
        lidAngle += lidSpeed;
        if (lidAngle > 60.0f) lidAngle = 60.0f;
        glutPostRedisplay();
    }
    if (lidClosing && lidAngle > 0.0f) {
        lidAngle -= lidSpeed;
        if (lidAngle < 0.0f) lidAngle = 0.0f;
        glutPostRedisplay();
    }

    // Medication status countdown logic
    if (isPillTaken) {
        int now = glutGet(GLUT_ELAPSED_TIME);  // Current time
        int delta = now - lastTime;
        pillTimer += delta;
        buttonTimer += delta;
        lastTime = now;

        // Button bounces back after 300 ms
        if (buttonTimer >= 300) {
            buttonDepth = 0.0f;
            isButtonPressed = false;
        }

        // LED and medication status reset after 5 seconds
        if (pillTimer >= 5000) {
            ledGreen = false;
            isPillTaken = false;
            pillTimer = 0;
            buttonTimer = 0;
            buttonDepth = 0.0f;
        }

        glutPostRedisplay();
    }
}


void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // Camera control (position + rotation)
    glTranslatef(0.0f, 0.0f, zoom);            // Zoom
    glRotatef(rotateX, 1.0f, 0.0f, 0.0f);       // Rotate around X
    glRotatef(rotateY, 0.0f, 1.0f, 0.0f);        // Rotate around Y

    drawSmartPillBox();

    // Draw text
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);   // Set orthographic projection for text display

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glColor3f(0.1f, 0.1f, 0.1f);

    const char* title = "Smart medicine box";
    int titleLen = strlen(title) * 10;
    int centerX = 400 - titleLen / 2;
    drawString(centerX, 570, title, GLUT_BITMAP_HELVETICA_18);

    drawString(40, 540, "Press 'o': Open the lid");
    drawString(40, 515, "Press 'c': Close the lid");
    drawString(40, 490, "Press 'space': Click button to switch to pill taken state");
    drawString(40, 465, "(will return to default after 5 seconds)");
    drawString(40, 435, "Left mouse button: Drag view");
    drawString(40, 410, "Scroll wheel: Zoom in/out");

    glEnable(GL_LIGHTING);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glutSwapBuffers();
}


void keyboard(unsigned char key, int x, int y) {
    if (key == 'o' || key == 'O') {
        //Open the lid
        lidOpening = true;
        lidClosing = false;
    } else if (key == 'c' || key == 'C') {
        //Close the lid
        lidClosing = true;
        lidOpening = false;
    } else if (key == ' ') {
         //Click the button
        ledGreen = true;
        isPillTaken = true;
        pillTimer = 0;
        isButtonPressed = true;
        buttonDepth = 0.035f;
        buttonTimer = 0;
        lastTime = glutGet(GLUT_ELAPSED_TIME);
        glutPostRedisplay();
    }
}


//Left mouse button drag and scroll wheel zoom
	void mouseButton(int button, int state, int x, int y) {
	    if (button == GLUT_LEFT_BUTTON) {
	        if (state == GLUT_DOWN) {
	            isDragging = true;
	            lastX = x; lastY = y;
	        } else isDragging = false;
	    }
	    if (button == 3) {
                zoom += 0.5f; glutPostRedisplay();
        }
	    else if (button == 4) {
	        zoom -= 0.5f; glutPostRedisplay();
        }
	}

	void mouseMotion(int x, int y) {
	    if (isDragging) {
	        rotateY += (x - lastX) * 0.5f;
	        rotateX += (y - lastY) * 0.5f;
	        lastX = x; lastY = y;
	        glutPostRedisplay();
	    }
	}


void myReshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / (float)h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(35.0, aspect, 1.0, 50.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}


//Main function
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(800, 600);
    glutCreateWindow("MyDisplay");
    init();
    glutDisplayFunc(display);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(updateScene);
    glutReshapeFunc(myReshape);
    glutMainLoop();
    return 0;
}

