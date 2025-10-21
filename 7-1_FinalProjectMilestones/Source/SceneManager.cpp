///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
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

	//EDITED BY CAMERON BECK
	//initialize the texture collection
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
	//EDITED BY CAMERON BECK
	//destroy the created OpenGL textures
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

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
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
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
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
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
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
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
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

//EDITED BY CAMERON BECK
/***********************************************************
 *  LoadSceneTextures()
 *
 * This method is used for preparing the 3D scene by loading
 * the shapes, textures in memory to support the 3D scene
 * rendering
 ***********************************************************/

void SceneManager::LoadSceneTextures()
{
	bool bReturn = false;

	bReturn = CreateGLTexture("Utilities/textures/CounterTop.jpg", "table");

	bReturn = CreateGLTexture("Utilities/textures/stainless.jpg", "necklamp");

	bReturn = CreateGLTexture("Utilities/textures/keyboard.jpg", "keyboard");

	bReturn = CreateGLTexture("Utilities/textures/ComputerScreen.jpg", "computerscreen");

	bReturn = CreateGLTexture("Utilities/textures/HexagonTile.jpg", "lampbody");

	bReturn = CreateGLTexture("Utilities/textures/BlueAndPurple.jpg", "cup");

	

	// after the texture image data is loaded into memory, the
	// loaded textures need to be bound to texture slots - there
	// are a total of 16 available slots for scene textures
	BindGLTextures();
}

/***********************************************************
  *  DefineObjectMaterials()
  *
  *  This method is used for configuring the various material
  *  settings for all of the objects within the 3D scene.
  ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	/*** STUDENTS - add the code BELOW for defining object materials. ***/
	/*** There is no limit to the number of object materials that can ***/
	/*** be defined. Refer to the code in the OpenGL Sample for help  ***/

	OBJECT_MATERIAL tableMaterial;
	tableMaterial.ambientColor = glm::vec3(0.1f, 0.1f, 0.1f);
	tableMaterial.ambientStrength = 0.3f;
	tableMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.3f);
	tableMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	tableMaterial.shininess = 30.0;
	tableMaterial.tag = "table";
	m_objectMaterials.push_back(tableMaterial);

	OBJECT_MATERIAL lampShadeMaterial;
	lampShadeMaterial.ambientColor = glm::vec3(0.4f,0.4f,0.4f);
	lampShadeMaterial.ambientStrength = 0.3f;
	lampShadeMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.3f);
	lampShadeMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	lampShadeMaterial.shininess = 80.0;
	lampShadeMaterial.tag = "lampshade";
	m_objectMaterials.push_back(lampShadeMaterial);

	OBJECT_MATERIAL lightbulbMaterial;
	lightbulbMaterial.ambientColor = glm::vec3(0.1f, 0.1f, 0.1f);
	lightbulbMaterial.ambientStrength = 4.0f;
	lightbulbMaterial.diffuseColor = glm::vec3(0.8f, 0.6f, 0.4f);
	lightbulbMaterial.specularColor = glm::vec3(1.5f, 1.5f, 1.5f);
	lightbulbMaterial.shininess = 100.0;
	lightbulbMaterial.tag = "lightbulb";
	m_objectMaterials.push_back(lightbulbMaterial);

	OBJECT_MATERIAL screenMaterial;
	screenMaterial.ambientColor = glm::vec3(0.1f, 0.1f, 0.1f);
	screenMaterial.ambientStrength = 1.5f;
	screenMaterial.diffuseColor = glm::vec3(0.4f, 0.4f, 0.4f);
	screenMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	screenMaterial.shininess = 50.0;
	screenMaterial.tag = "screen";
	m_objectMaterials.push_back(screenMaterial);

	OBJECT_MATERIAL cupMaterial;
	cupMaterial.ambientColor = glm::vec3(0.1f, 0.1f, 0.1f);
	cupMaterial.ambientStrength = 1.5f;
	cupMaterial.diffuseColor = glm::vec3(0.4f, 0.0f, 0.4f);
	cupMaterial.specularColor = glm::vec3(0.9f, 0.9f, 0.9f);
	cupMaterial.shininess = 60.0;
	cupMaterial.tag = "cup";
	m_objectMaterials.push_back(cupMaterial);

}
/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.  There are up to 4 light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// this line of code is NEEDED for telling the shaders to render 
	// the 3D scene with custom lighting, if no light sources have
	// been added then the display window will be black - to use the 
	// default OpenGL lighting then comment out the following line
	//m_pShaderManager->setBoolValue(g_UseLightingName, true);

	/*** STUDENTS - add the code BELOW for setting up light sources ***/
	/*** Up to four light sources can be defined. Refer to the code ***/
	/*** in the OpenGL Sample for help                              ***/

	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	m_pShaderManager->setVec3Value("lightSources[0].position", -8.0f, 5.0f, 3.0f);
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", 0.01f, 0.01f, 0.01f);
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", 0.1f, 0.1f, 0.1f);
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 12.0f);
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.01f);

	m_pShaderManager->setVec3Value("lightSources[1].position", 8.0f, 2.0f, 6.0f);
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", 0.01f, 0.01f, 0.01f);
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", 0.5f, 0.5f, 0.5f);
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 12.0f);
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.01f);

	m_pShaderManager->setVec3Value("lightSources[2].position", -5.0f, 3.0f, 0.0f);
	m_pShaderManager->setVec3Value("lightSources[2].ambientColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", 0.8f, 0.8f, 0.8f);
	m_pShaderManager->setVec3Value("lightSources[2].specularColor", 0.0f, 0.0f, 0.0f);
	m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 12.0f);
	m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.2f);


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
	//EDITED BY CAMERON BECK
	//load the scene textures, define object materials and 
	//set up scene lights for the 3D scene.
	LoadSceneTextures();
	DefineObjectMaterials();
	SetupSceneLights();

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadTorusMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	//All the following objects are rendered to the 3D scene
	RenderTable();
	RenderLamp();
	RenderLaptop();
	RenderLaptopStand();
	RenderMouse();
	RenderCup();
}	

/***********************************************************
 *  RenderTable()
 *
 *  This method is used for rendering the table plane 
 *	in the 3D scene
 ***********************************************************/
void SceneManager::RenderTable() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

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


	//SetShaderColor(.95, .95, .70, 1);
	SetShaderTexture("table");
	SetTextureUVScale(1.0, 1.0);
	SetShaderMaterial("table");
	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
}
/***********************************************************
 *  RenderLamp()
 *
 *  This Method Generates the lamp in the 3D scene
 ***********************************************************/

void SceneManager::RenderLamp() {
	/****************************************************************/

	//START MILESTONE 2 (MODULE 3-3) - THE LAMP

	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//----------------------------LAMP BASE--------------------------//
	scaleXYZ = glm::vec3(5.0f, 1.0f, 3.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = -40.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-15.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.05, .05, .05, 1);
	SetShaderTexture("lampbody");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	//----------------------------FRONT HALF CYLINDER BASE THIN BOX 1-------------------------------//
	scaleXYZ = glm::vec3(3.4f, 1.5f, 0.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 45.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 0.85f, 2.8f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.0, .0, .0, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------------------FRONT HALF CYLINDER BASE THIN BOX 2------------------------------//
	scaleXYZ = glm::vec3(5.15f, 1.5f, 0.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 45.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.8f, 1.0f, 2.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.0, .0, .0, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------------------BACK HALF CYLINDER BASE HALF TORUS------------------------------//
	scaleXYZ = glm::vec3(3.0f, 6.5f, 5.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = -90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 45.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-13.5f, 1.0f, 1.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.0, .0, .0, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawHalfTorusMesh();

	//----------------------------BACK HALF CYLINDER BASE THIN BOX--------------------------------//
	scaleXYZ = glm::vec3(7.0f, 1.8f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 45.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-13.5f, 1.0f, 1.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.0, .0, .0, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//--------------------------NECK OF THE LAMP----------------------------//
	//UPDATED THE SCALING AN POSITON OF THE NECT OF THE LAMP FOR
	//PROPER ORTHOGRAPHIC AND PERSPECTIVE VIEW
	scaleXYZ = glm::vec3(6.4f, 1.6f, 1.0f);
	// set the XYZ rotation for the mesh
	XrotationDegrees = -7.0f;
	YrotationDegrees = -50.0f;
	ZrotationDegrees = 100.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-18.0f, 7.8f, -4.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("necklamp");

	// draw the mesh with transformation values
	m_basicMeshes->DrawHalfTorusMesh();
	//--------------------------BACK PART OF THE LAMP, CYLINDER----------------------//
	scaleXYZ = glm::vec3(2.0f, 3.0f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = -52.0f;
	YrotationDegrees = -40.0f;
	ZrotationDegrees = 50.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-17.5f, 13.3f, -3.9f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.05, .05, .05, 1);
	SetShaderTexture("lampbody");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	//--------------------------BACK OF THE BLACK PART LAMP SWITCH CYLINDER----------//
	scaleXYZ = glm::vec3(0.5f, 1.0f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = -52.0f;
	YrotationDegrees = -40.0f;
	ZrotationDegrees = 50.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-19.5f, 14.0f, -6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.15, .15, .15, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	//--------------------------LAMPSHADE-----------------------------------//
	//scaleXYZ = glm::vec3(3.5f, 7.0f, 3.9f);
	scaleXYZ = glm::vec3(4.3f, 10.3f, 3.9f);

	// set the XYZ rotation for the mesh
	//XrotationDegrees = -75.0f;
	//YrotationDegrees = 00.0f;
	//ZrotationDegrees = 30.0f;

	XrotationDegrees = -55.0f; //-82
	YrotationDegrees = 00.0f; // 0
	ZrotationDegrees = 45.0f; //45

	// set the XYZ position for the mesh
	//positionXYZ = glm::vec3(-11.6f, 12.8f, 2.2f);

	positionXYZ = glm::vec3(-11.4f, 10.5f, 1.6f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.6, 0.6, 0.6, 0.3);
	// SetShaderTexture();
	SetShaderMaterial("lampshade");
	// draw the mesh with transformation values
	m_basicMeshes->DrawHalfSphereMesh();

	//--------------------------FRONT PART OF THE LAMP HALF SPHERE----------//
	scaleXYZ = glm::vec3(2.5f, 0.5f, 2.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = -52.0f;
	YrotationDegrees = -40.0f;
	ZrotationDegrees = 50.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-17.0f, 13.3f, -3.9f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(.05, .05, .05, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawHalfSphereMesh();
	//--------------------------LAMP LIGHTBULB-----------------------------------//
	scaleXYZ = glm::vec3(1.90f, 1.90f, 2.70f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 32.0f;
	ZrotationDegrees = 10.0f;

	// set the XYZ position for the mesh
	//positionXYZ = glm::vec3(-16.0f, 13.0f, -2.2f);
	positionXYZ = glm::vec3(-16.5f, 13.2f, -2.7f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.8, 0.7, 0.5, 1);
	// SetShaderTexture();
	SetShaderMaterial("lightbulb");
	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();
	//END OF MILESTONE 2 (MODULE 3-3)
}

/***********************************************************
 *  RenderLaptop()
 *
 *  This Method Generates the Laptop in the 3D Scene with
 *	the computer screen, keyboard and touchpad altogether.
 ***********************************************************/
void SceneManager::RenderLaptop() {
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	//-----------------LAPTOP - BOTTOM HALF BASE---------------------------//
	scaleXYZ = glm::vec3(15.0f, 0.5f, 7.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 35.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 2.5f, 0.0f); //z = -3.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.1, 0.1, 0.1, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP - BOTTOM HALF KEYBOARD TEXTURE---------------------------//
	scaleXYZ = glm::vec3(14.0f, 0.01f, 4.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 35.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 3.5f, -0.8f);//z = -3.8

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 0, 0, 1);
	SetShaderTexture("keyboard");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP - BOTTOM HALF TOUCHPAD---------------------------//
	scaleXYZ = glm::vec3(4.0f, 0.5f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 35.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 1.2f, 2.0f); //z = -1.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0, 0, 0, 1);


	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP - TOP HALF BASE---------------------------//
	scaleXYZ = glm::vec3(15.0f, 0.5f, 7.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 7.8f, -3.0f); //z = 6.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.1, 0.1, 0.1, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP - TOP HALF MONITOR---------------------------//
	scaleXYZ = glm::vec3(14.0f, 0.01f, 6.8f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 7.6f, -2.7f); // z= -5.7

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.1, 0.1, 0.1, 1);
	SetShaderTexture("computerscreen");
	SetShaderMaterial("screen");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
}

/***********************************************************
 *  RenderLaptopStand()
 *
 *  This Method Generates the Laptop stand in the 3D scene
 *	holding the laptop in place
 ***********************************************************/
void SceneManager::RenderLaptopStand() {
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	//-----------------LAPTOP STAND - TOP PART---------------------------//
	scaleXYZ = glm::vec3(15.0f, 0.2f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 35.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 2.8f, -1.0f); //z = -4.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.0, 0.0, 0.0, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - TOP PART - BOTTOM PIECE HOLDER---------------------------//
	scaleXYZ = glm::vec3(6.0f, 0.2f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = -50.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 0.0f, 3.0f); //z = 0.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.05, 0.05, 0.05, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - BOTTOM PART---------------------------//
	scaleXYZ = glm::vec3(15.0f, 0.5f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(5.5f, 0.0f, -2.0f); // z = -5.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.0, 0.0, 0.0, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - LEFT CYLINDER HINGE---------------------------//
	scaleXYZ = glm::vec3(0.2f, 3.8f, 0.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.80f, 0.0f, -2.5f); //z = -5.5

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	//-----------------LAPTOP STAND - LEFT BOTTOM BOX SUPPORT 1---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.88f, 0.2f, -3.0f); // z = -6.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - LEFT BOTTOM BOX SUPPORT 2---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.88f, 0.2f, -4.0f); // z = -7.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	//SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - LEFT BOTTOM BOX SUPPORT 3---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.88f, 0.2f, -5.0f); //z=-8.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - LEFT BOTTOM BOX SUPPORT 4---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.88f, 0.2f, -6.0f); //z=-9.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - RIGHT CYLINDER HINGE---------------------------//
	scaleXYZ = glm::vec3(0.2f, 3.8f, 0.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.80f, 0.0f, -2.5f); //z=-5.5

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	//-----------------LAPTOP STAND - RIGHT BOTTOM BOX SUPPORT 1---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.80f, 0.2f, -3.0f);//z=-6.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - RIGHT BOTTOM BOX SUPPORT 2---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.80f, 0.2f, -4.0f);//z=-7.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - RIGHT BOTTOM BOX SUPPORT 3---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.80f, 0.2f, -5.0f);//z=-8.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - RIGHT BOTTOM BOX SUPPORT 4---------------------------//
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.80f, 0.2f, -6.0f);//z=-9.0

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//-----------------LAPTOP STAND - MIDDLE CYLINDER HINGE---------------------------//
	scaleXYZ = glm::vec3(0.2f, 14.92f, 0.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.92f, 3.5f, -2.5f); //z=-5.5

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.10, 0.10, 0.10, 1);
	// SetShaderTexture();

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
}

/***********************************************************
 *  RenderMouse()
 * This renders the mouse for the scene.
 * Added a touch pad to improve mouse visibility for the scene
 ***********************************************************/
void SceneManager::RenderMouse(){
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	//-----------------------BOTTOM MOUSE---------------------//
	scaleXYZ = glm::vec3(0.5f, 0.1f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(16.0f, 0.0f, 5.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.1, 0.1, 0.1, 1);

	m_basicMeshes->DrawTaperedCylinderMesh();

	//-----------------------BOTTOM MOUSE---------------------//

	scaleXYZ = glm::vec3(0.5f, 0.1f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(16.0f, 0.1f, 5.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.1, 0.1, 0.1, 1);

	m_basicMeshes->DrawTaperedCylinderMesh();

	//-----------------------TOP MOUSE---------------------//

	scaleXYZ = glm::vec3(0.5f, 0.1f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(16.0f, 0.12f, 4.7f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.5, 0.5, 0.5, 1);

	m_basicMeshes->DrawTaperedCylinderMesh();

	//-----------------------MOUSE WHEEL---------------------//
	scaleXYZ = glm::vec3(0.1f, 0.1f, 0.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(16.0f, 0.14f, 4.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.1, 0.1, 0.1, 1);

	m_basicMeshes->DrawCylinderMesh();

	//-----------------------MOUSE PAD-----------------------//
	scaleXYZ = glm::vec3(2.0f, 0.5f, 2.0f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(16.0f, 0.01f, 5.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0, 0, 0, 1);

	m_basicMeshes->DrawPlaneMesh();
}

 /***********************************************************
  *  RenderCup()
  * This generates the cup for the scene
  ***********************************************************/
void SceneManager::RenderCup() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	//-----------------------BOTTOM HALF---------------------//
	scaleXYZ = glm::vec3(2.0f, 3.0f, 2.0f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-17.0f, 0.0f, 8.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//SetShaderColor(0.5, 0, .5, 1);
	SetShaderTexture("cup");
	SetShaderMaterial("cup");

	m_basicMeshes->DrawCylinderMesh();
	//-----------------------TOP HALF---------------------//
	scaleXYZ = glm::vec3(2.5f, 6.0f, 2.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-17.0f, 3.0f, 8.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//SetShaderColor(0.5, 0, .5, 1);
	SetShaderTexture("cup");
	SetShaderMaterial("cup");


	m_basicMeshes->DrawCylinderMesh();
	//-----------------------CUP RIM---------------------//
	scaleXYZ = glm::vec3(2.2f, 2.2f, 0.5f);

	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-17.0f, 8.94f, 8.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.5, 0.5, 0.5, 1);

	m_basicMeshes->DrawTorusMesh();
}
