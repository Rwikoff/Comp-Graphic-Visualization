///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	MODIFIED BY: Rebecca Scranton - April 2026
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();

	// initialize the texture collection
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
	// destroy the created OpenGL textures
	DestroyGLTextures();
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	unsigned int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ,
	glm::vec3 offset)
{
	// variables for this method
	glm::mat4 model;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ + offset);

	model = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, model);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

 /***********************************************************
  *  LoadSceneTextures()
  *
  *  This method is used for preparing the 3D scene by loading
  *  the shapes, textures in memory to support the 3D scene
  *  rendering
  ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	/*** STUDENTS - add the code BELOW for loading the textures that ***/
	/*** will be used for mapping to objects in the 3D scene. Up to  ***/
	/*** 16 textures can be loaded per scene. Refer to the code in   ***/
	/*** the OpenGL Sample for help.                                 ***/

	// Load new textures 
	CreateGLTexture("textures/GreyPlank.jpg", "GreyPlank");
	CreateGLTexture("textures/GreyEnd.jpg", "GreyEnd");
	CreateGLTexture("textures/rope.jpg", "Rope");
	CreateGLTexture("textures/DarkMetal.jpg", "DarkMetal");
	CreateGLTexture("textures/Gold.png", "Gold");
	CreateGLTexture("textures/floor.jpg", "Floor");
	CreateGLTexture("textures/sand.png", "Sand");
	CreateGLTexture("textures/stone.jpg", "Stone");
	CreateGLTexture("textures/leaves.jpg", "JuniperFoliage");
	CreateGLTexture("textures/wood.jpg", "Wood");

	// after the texture image data is loaded into memory, the
	// loaded textures need to be bound to texture slots - there
	// are a total of 16 available slots for scene textures
	BindGLTextures();
}

/***********************************************************
 * DefineObjectMaterials()
 *
 * This method is used for configuring the various material
 * settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// 1. Matte Material 
	OBJECT_MATERIAL matteMaterial;
	matteMaterial.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f);
	matteMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);
	matteMaterial.shininess = 2.0f;
	matteMaterial.tag = "MatteMaterial";
	m_objectMaterials.push_back(matteMaterial);

	// 2. Shiny Material 
	OBJECT_MATERIAL shinyMaterial;
	shinyMaterial.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f);
	shinyMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	shinyMaterial.shininess = 32.0f;
	shinyMaterial.tag = "ShinyMaterial";
	m_objectMaterials.push_back(shinyMaterial);
}

/***********************************************************
 * SetupSceneLights()
 *
 * This method is called to add and configure the light
 * sources for the 3D scene.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// Enable custom lighting in the shader
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// --- 1. Primary Light (The Sun - Directional Light) ---
	m_pShaderManager->setVec3Value("directionalLight.direction", -0.2f, -1.0f, -0.3f);
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.9f, 0.8f, 0.7f); 
	m_pShaderManager->setVec3Value("directionalLight.specular", 0.5f, 0.5f, 0.5f);
	m_pShaderManager->setBoolValue("directionalLight.bActive", true); 

	// --- 2. Secondary Light (Sky Bounce - Point Light) ---
	m_pShaderManager->setVec3Value("pointLights[0].position", 8.0f, 4.0f, 3.0f);
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.1f, 0.1f, 0.1f);
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 0.2f, 0.2f, 0.3f);
	m_pShaderManager->setVec3Value("pointLights[0].specular", 0.1f, 0.1f, 0.1f);
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);
}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// load the textures for the 3D scene
	LoadSceneTextures();

	// define the materials that will be used for the objects
	DefineObjectMaterials();

	// add and define the light sources for the 3D scene
	SetupSceneLights();

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadConeMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/******************************************************************/
	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(15.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Set floor to paving stone texture
	SetShaderTexture("Floor");
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	/****************************************************************/
	/*** WOODEN GONG FRAME                                        ***/
	/****************************************************************/

	// --- 1. Left Vertical Post ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 6.0f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 3.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for long side of post
	SetShaderTexture("GreyPlank");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::right);
	SetShaderMaterial("MatteMaterial");

	// set color for short side of post
	SetShaderTexture("GreyEnd");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::bottom);
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 2. Right Vertical Post ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 6.0f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 3.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for long side of post
	SetShaderTexture("GreyPlank");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::right);
	SetShaderMaterial("MatteMaterial");

	// set color for short side of post
	SetShaderTexture("GreyEnd");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::bottom);
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 3. Top Horizontal Beam ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(8.0f, 0.5f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 6.0f, 3.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for long side of post
	SetShaderTexture("GreyPlank");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::bottom);
	SetShaderMaterial("MatteMaterial");

	// set color for short side of post
	SetShaderTexture("GreyEnd");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::right);
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 4. Lower Crossbeam ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(6.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 1.0f, 3.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for long side of post
	SetShaderTexture("GreyPlank");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::bottom);
	SetShaderMaterial("MatteMaterial");

	// set color for short side of post
	SetShaderTexture("GreyEnd");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::right);
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 5. Left Foot ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.5f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 0.25f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for long side of post
	SetShaderTexture("GreyPlank");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::right);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::bottom);
	SetShaderMaterial("MatteMaterial");

	// set color for short side of post
	SetShaderTexture("GreyEnd");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::back);
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();


	// --- 6. Right Foot ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.5f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 0.25f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for long side of post
	SetShaderTexture("GreyPlank");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::right);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::bottom);
	SetShaderMaterial("MatteMaterial");

	// set color for short side of post
	SetShaderTexture("GreyEnd");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::back);
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************/
	/*** METAL GONG DISC                                          ***/
	/****************************************************************/

	// --- 1. Outside Circle ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(2.0f, 0.1f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(10.95f, 3.5f, 3.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// set color to a dark metal texture
	SetShaderTexture("DarkMetal");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// --- 2. Middle Circle ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.5f, 0.1f, 1.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(10.85f, 3.5f, 3.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// set color to gold texture
	SetShaderTexture("Gold");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// --- 3. Center Circle ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.1f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(10.75f, 3.5f, 3.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// set color to a dark metal texture
	SetShaderTexture("DarkMetal");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// --- 4. Left Hanging Rope ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.05f, 1.5f, 0.05f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 5.0f, 2.05f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// set color to rope texture
	SetShaderTexture("Rope");
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();


	// --- 5. Right Hanging Rope ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.05f, 1.5f, 0.05f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(11.0f, 5.0f, 4.05f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// set color to rope texture
	SetShaderTexture("Rope");
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	/*** WOODEN SAND PIT                                          ***/
	/****************************************************************/

	// --- 1. Front Border ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(18.5f, 0.5f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.25f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for the post
	SetShaderTexture("GreyPlank");
	SetShaderMaterial("MatteMaterial");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 2. Back Border ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(18.5f, 0.5f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.25f, -6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for the post
	SetShaderTexture("GreyPlank");
	SetShaderMaterial("MatteMaterial");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 3. Left Border ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.5f, 11.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.0f, 0.25f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for the post
	SetShaderTexture("GreyPlank");
	SetShaderMaterial("MatteMaterial");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 4. Right Border ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.5f, 11.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(9.0f, 0.25f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// set color for the post
	SetShaderTexture("GreyPlank");
	SetShaderMaterial("MatteMaterial");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 5. Sand Surface ---
	// set the XYZ scale for the mesh 
	scaleXYZ = glm::vec3(8.75f, 0.5f, 5.75f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.1f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// Set the shader to use the sand texture
	SetShaderTexture("Sand");
	SetShaderMaterial("MatteMaterial");

	// draw the plane mesh
	m_basicMeshes->DrawPlaneMesh();

	/****************************************************************/
	/*** STACKED ZEN STONES (CAIRN)                               ***/
	/****************************************************************/

	// --- 1. Base Stone (Largest) ---
	// set the XYZ scale for the mesh
	// Squashed Y to make it a flat disk
	scaleXYZ = glm::vec3(1.5f, 0.4f, 1.5f); 

	// set the XYZ rotation for the mesh
	// Slight rotation for natural irregularity
	XrotationDegrees = 0.0f;
	YrotationDegrees = 15.0f; 
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-3.5f, 0.4f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the stone texture
	SetShaderTexture("Stone");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// --- 2. Second Stone ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.2f, 0.35f, 1.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = -20.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-3.5f, 0.9f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the stone texture
	SetShaderTexture("Stone");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// --- 3. Third Stone ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.9f, 0.3f, 0.9f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 10.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-3.5f, 1.4f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the stone texture
	SetShaderTexture("Stone");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// --- 4. Fourth Stone ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.25f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = -45.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-3.5f, 1.8f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the stone texture
	SetShaderTexture("Stone");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// --- 5. Top Stone (Smallest) ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.35f, 0.2f, 0.35f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 30.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-3.5f, 2.2f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the stone texture
	SetShaderTexture("Stone");
	SetShaderMaterial("ShinyMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	/****************************************************************/
	/*** JUNIPER BUSH (Cone on Sphere)                            ***/
	/****************************************************************/

	// --- 1. The Rounded Base ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.75f, 0.70f, 1.75f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(3.7f, 0.75f, 0.0f); 

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the juniper foliage texture
	SetShaderTexture("JuniperFoliage");
	SetShaderMaterial("MatteMaterial"); 
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// --- 2. The Tapered Top (Cone) ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.75f, 4.0f, 1.75f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	
	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(3.7f, 0.85f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// Set the shader to use the juniper foliage texture
	SetShaderTexture("JuniperFoliage");
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawConeMesh();

	/****************************************************************/
	/*** WOODEN RAKE                                              ***/
	/****************************************************************/

	// --- 1. Rake Handle ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, 6.0f, 0.1f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; 
	YrotationDegrees = 55.0f; 
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 0.60f, 4.0f); 

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the grey plank texture
	SetShaderTexture("Wood");
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// --- 2. Rake Head ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(2.0f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 55.0f; 
	ZrotationDegrees = 0.0f;

	// Positioned at the end of the handle
	positionXYZ = glm::vec3(-6.0f, 0.60f, 4.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Set the shader to use the grey plank texture
	SetShaderTexture("Wood");
	SetShaderMaterial("MatteMaterial");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// --- 3. Rake Tines (The Teeth) ---
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.04f, 0.6f, 0.04f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// Tine 1
	// Positioned at the end of the handle
	positionXYZ = glm::vec3(-5.6f, 0.07f, 3.4f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// Tine 2
	// Positioned at the end of the handle
	positionXYZ = glm::vec3(-5.8f, 0.07f, 3.7f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// Tine 3
	// Positioned at the end of the handle
	positionXYZ = glm::vec3(-6.0f, 0.07f, 4.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// Tine 4
	// Positioned at the end of the handle
	positionXYZ = glm::vec3(-6.2f, 0.07f, 4.3f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// Tine 5
	// Positioned at the end of the handle
	positionXYZ = glm::vec3(-6.4f, 0.07f, 4.6f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
}
