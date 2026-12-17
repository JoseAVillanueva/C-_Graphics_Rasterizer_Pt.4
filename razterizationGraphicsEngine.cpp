#include "olcConsoleGameEngine.h"
#include <fstream>
#include <strstream>
#include <algorithm>
#include <string>


struct vec2D {
	float u = 0.0f;
	float v = 0.0f;
	float w = 1.0f;
};

struct vec3D {
	float x_coordinate = 0;
	float y_coordinate = 0;
	float z_coordinate = 0;
	float w = 1;
};

struct triangle {
	vec3D points[3];
	vec2D textureCoordinates[3];
	wchar_t sym;
	short color;
};

struct mesh {
	std::vector<triangle> meshObject;

	//method being utilized to load an obj file 
	bool loadFromObjectFile(std::string fileName, bool hasTexture = false) {
		std::ifstream inputFile(fileName);

		if (!inputFile.is_open()) {
			return false;
		}
		
		//Local Cache of verts
		std::vector<vec3D> verticies;
		std::vector<vec2D> textures;

		while (!inputFile.eof()) {
			
			//creating an input stream to collect a line of text and obtain 
			//the data for each of the verticies within a given file.
			//if a string of text begins with 'v' then its a vertex and its data is saved into a vec3D structure 
			//if a string of text begins with 'f' then the indexs for the given vertices of a triangle are loaded into the mesh structure
			char data[128];
			inputFile.getline(data, 128);
			
			std::strstream fileData;
			fileData << data;

			char junk;

			if (data[0] == 'v') {
				if (data[1] == 't') {
					vec2D v;
					fileData >> junk >> junk >> v.u >> v.v;
					textures.push_back(v);
				}
				else {
					vec3D v;
					fileData >> junk >> v.x_coordinate >> v.y_coordinate >> v.z_coordinate;
					verticies.push_back(v);
				}
			}

			if (!hasTexture) {
				if (data[0] == 'f') {
					int f[3];
					fileData >> junk >> f[0] >> f[1] >> f[2];
					meshObject.push_back({ verticies[f[0] - 1], verticies[f[1] - 1], verticies[f[2] - 1] });
				}
			}
			else {
				if (data[0] == 'f'){
					fileData >> junk;

					std::string tokens[6];
					int tokenCount = -1;


					while (!fileData.eof())
					{
						char c = fileData.get();
						if (c == ' ' || c == '/')
							tokenCount++;
						else
							tokens[tokenCount].append(1, c);
					}

					tokens[tokenCount].pop_back();


					meshObject.push_back({ verticies[stoi(tokens[0]) - 1], verticies[stoi(tokens[2]) - 1], verticies[stoi(tokens[4]) - 1],
						textures[stoi(tokens[1]) - 1], textures[stoi(tokens[3]) - 1], textures[stoi(tokens[5]) - 1] });

				}
			}
		}

		return true;
	}
};

struct matrixStructure {
	int ROWS = 4,
		COLUMNS = 4;
	float matrix[4][4] = { 0 };
};

class olcEngine3D : public olcConsoleGameEngine {
public:
	olcEngine3D() {
		m_sAppName = L"3D Demo";
	}

private:
	mesh meshCube;
	matrixStructure matrixProjection;	//Matrix that converts from view space to screen space
	vec3D camera;						//Location of camera in world space
	vec3D lookDirection;				//Direction vector along the direction camera points
	float yaw = 0.0f;					//FPS Camera rotation in XZ plane
	float matrixThetaRotation = 0.0f;	//Spins world transform 
	olcSprite* spriteTexture1;

	vec3D matrixMultiplyVector(matrixStructure& matrix, vec3D& vec1) {
		vec3D vec;
		vec.x_coordinate = vec1.x_coordinate * matrix.matrix[0][0] + vec1.y_coordinate * matrix.matrix[1][0] + vec1.z_coordinate * matrix.matrix[2][0] + vec1.w * matrix.matrix[3][0];
		vec.y_coordinate = vec1.x_coordinate * matrix.matrix[0][1] + vec1.y_coordinate * matrix.matrix[1][1] + vec1.z_coordinate * matrix.matrix[2][1] + vec1.w * matrix.matrix[3][1];
		vec.z_coordinate = vec1.x_coordinate * matrix.matrix[0][2] + vec1.y_coordinate * matrix.matrix[1][2] + vec1.z_coordinate * matrix.matrix[2][2] + vec1.w * matrix.matrix[3][2];
		vec.w = vec1.x_coordinate * matrix.matrix[0][3] + vec1.y_coordinate * matrix.matrix[1][3] + vec1.z_coordinate * matrix.matrix[2][3] + vec1.w * matrix.matrix[3][3];
		return vec;
	}

	matrixStructure matrixMakeIdentity() {
		matrixStructure matrix;
		matrix.matrix[0][0] = 1.0f;
		matrix.matrix[1][1] = 1.0f;
		matrix.matrix[2][2] = 1.0f;
		matrix.matrix[3][3] = 1.0f;
		return matrix;
	}

	matrixStructure matrixMakeRotationXaxis(float angleRad) {
		matrixStructure matrix;
		matrix.matrix[0][0] = 1.0f;
		matrix.matrix[1][1] = cosf(angleRad);
		matrix.matrix[1][2] = sinf(angleRad);
		matrix.matrix[2][1] = -sinf(angleRad);
		matrix.matrix[2][2] = cosf(angleRad);
		matrix.matrix[3][3] = 1.0f;
		return matrix;
	}

	matrixStructure matrixMakeRotationYaxis(float angleRad) {
		matrixStructure matrix;
		matrix.matrix[0][0] = cosf(angleRad);
		matrix.matrix[0][2] = sinf(angleRad);
		matrix.matrix[2][0] = -sinf(angleRad);
		matrix.matrix[1][1] = 1.0f;
		matrix.matrix[2][2] = cosf(angleRad);
		matrix.matrix[3][3] = 1.0f;
		return matrix;
	}

	matrixStructure matrixMakeRotationZaxis(float angleRad) {
		matrixStructure matrix;
		matrix.matrix[0][0] = cosf(angleRad);
		matrix.matrix[0][1] = sinf(angleRad);
		matrix.matrix[1][0] = -sinf(angleRad);
		matrix.matrix[1][1] = cosf(angleRad);
		matrix.matrix[2][2] = 1.0f;
		matrix.matrix[3][3] = 1.0f;
		return matrix;
	}

	matrixStructure matrixMakeTranslation(float x, float y, float z) {
		matrixStructure matrix;
		matrix.matrix[0][0] = 1.0f;
		matrix.matrix[1][1] = 1.0f;
		matrix.matrix[2][2] = 1.0f;
		matrix.matrix[3][3] = 1.0f;
		matrix.matrix[3][0] = x;
		matrix.matrix[3][1] = y;
		matrix.matrix[3][2] = z;
		return matrix;
	}

	matrixStructure matrixMakeProjection(float fieldOfViewDegrees, float aspectRatio, float fieldOfViewNear, float fieldOfViewFar) {
		float fieldOfViewRadians = 1.0f / tanf(fieldOfViewDegrees * 0.5f / 180.0f * 3.14159f);
		matrixStructure matrix;
		matrix.matrix[0][0] = aspectRatio * fieldOfViewRadians;
		matrix.matrix[1][1] = fieldOfViewRadians;
		matrix.matrix[2][2] = fieldOfViewFar / (fieldOfViewFar - fieldOfViewNear);
		matrix.matrix[3][2] = (-fieldOfViewFar * fieldOfViewNear) / (fieldOfViewFar - fieldOfViewNear);
		matrix.matrix[2][3] = 1.0f;
		matrix.matrix[3][3] = 0.0f;
		return matrix;
	}

	matrixStructure matrixMultiplyMatrix(matrixStructure& matrix1, matrixStructure& matrix2) {
		matrixStructure matrix;
		for (int columns = 0; columns < 4; columns++) {
			for (int rows = 0; rows < 4; rows++) {
				matrix.matrix[rows][columns] =
					matrix1.matrix[rows][0] * matrix2.matrix[0][columns] +
					matrix1.matrix[rows][1] * matrix2.matrix[1][columns] +
					matrix1.matrix[rows][2] * matrix2.matrix[2][columns] +
					matrix1.matrix[rows][3] * matrix2.matrix[3][columns];
			}
		}

		return matrix;
	}

	matrixStructure matrixPointAt(vec3D& position, vec3D& target, vec3D& up) {
		//Calculate the new forward direction
		vec3D newForward = vectorSubtract(target, position);
		newForward = vectorNormalise(newForward);

		//Calculate the new up direction
		vec3D a = vectorMultiply(newForward, vectorDotProduct(up, newForward));
		vec3D newUp = vectorSubtract(up, a);
		newUp = vectorNormalise(newUp);

		//Calculate the new right direction, its just a cross product
		vec3D newRight = vectorCrossProduct(newUp, newForward);

		//Consturct Dimensioning and Translation Matrix
		matrixStructure matrix;
		matrix.matrix[0][0] = newRight.x_coordinate;
		matrix.matrix[0][1] = newRight.y_coordinate;
		matrix.matrix[0][2] = newRight.z_coordinate;
		matrix.matrix[0][3] = 0.0f;
		matrix.matrix[1][0] = newUp.x_coordinate;
		matrix.matrix[1][1] = newUp.y_coordinate;
		matrix.matrix[1][2] = newUp.z_coordinate;
		matrix.matrix[1][3] = 0.0f;
		matrix.matrix[2][0] = newForward.x_coordinate;
		matrix.matrix[2][1] = newForward.y_coordinate;
		matrix.matrix[2][2] = newForward.z_coordinate;
		matrix.matrix[2][3] = 0.0f;
		matrix.matrix[3][0] = position.x_coordinate;
		matrix.matrix[3][1] = position.y_coordinate;
		matrix.matrix[3][2] = position.z_coordinate;
		matrix.matrix[3][3] = 1.0f;

		return matrix;
	}

	//This is only for Rotation/Translation Matrices
	matrixStructure matrixQuickInverse(matrixStructure& m) {
		matrixStructure matrix;
		matrix.matrix[0][0] = m.matrix[0][0]; matrix.matrix[0][1] = m.matrix[1][0]; matrix.matrix[0][2] = m.matrix[2][0]; matrix.matrix[0][3] = 0.0f;
		matrix.matrix[1][0] = m.matrix[0][1]; matrix.matrix[1][1] = m.matrix[1][1]; matrix.matrix[1][2] = m.matrix[2][1]; matrix.matrix[1][3] = 0.0f;
		matrix.matrix[2][0] = m.matrix[0][2]; matrix.matrix[2][1] = m.matrix[1][2]; matrix.matrix[2][2] = m.matrix[2][2]; matrix.matrix[2][3] = 0.0f;
		matrix.matrix[3][0] = -(m.matrix[3][0] * matrix.matrix[0][0] + m.matrix[3][1] * matrix.matrix[1][0] + m.matrix[3][2] * matrix.matrix[2][0]);
		matrix.matrix[3][1] = -(m.matrix[3][0] * matrix.matrix[0][1] + m.matrix[3][1] * matrix.matrix[1][1] + m.matrix[3][2] * matrix.matrix[2][1]);
		matrix.matrix[3][2] = -(m.matrix[3][0] * matrix.matrix[0][2] + m.matrix[3][1] * matrix.matrix[1][2] + m.matrix[3][2] * matrix.matrix[2][2]);
		matrix.matrix[3][3] = 1.0f;
		return matrix;
	}

	vec3D vectorAdd(vec3D& vec1, vec3D& vec2) {
		return { vec1.x_coordinate + vec2.x_coordinate,
			vec1.y_coordinate + vec2.y_coordinate,
			vec1.z_coordinate + vec2.z_coordinate };
	}

	vec3D vectorSubtract(vec3D& vec1, vec3D& vec2) {
		return { vec1.x_coordinate - vec2.x_coordinate,
			vec1.y_coordinate - vec2.y_coordinate,
			vec1.z_coordinate - vec2.z_coordinate };
	}

	vec3D vectorMultiply(vec3D& vec1, float k) {
		return { vec1.x_coordinate * k,
			vec1.y_coordinate * k,
			vec1.z_coordinate * k };
	}

	vec3D vectorDivide(vec3D& vec1, float k) {
		return { vec1.x_coordinate / k,
			vec1.y_coordinate / k,
			vec1.z_coordinate / k };
	}

	float vectorDotProduct(vec3D& vec1, vec3D& vec2) {
		return vec1.x_coordinate * vec2.x_coordinate +
			vec1.y_coordinate * vec2.y_coordinate +
			vec1.z_coordinate * vec2.z_coordinate;
	}

	float vectorLength(vec3D& vec) {
		return sqrtf(vectorDotProduct(vec, vec));
	}

	vec3D vectorNormalise(vec3D& vec) {
		float length = vectorLength(vec);
		return { vec.x_coordinate / length,
			vec.y_coordinate / length,
			vec.z_coordinate / length };
	}

	vec3D vectorCrossProduct(vec3D& vec1, vec3D& vec2) {
		vec3D vec;
		vec.x_coordinate = vec1.y_coordinate * vec2.z_coordinate - vec1.z_coordinate * vec2.y_coordinate;
		vec.y_coordinate = vec1.z_coordinate * vec2.x_coordinate - vec1.x_coordinate * vec2.z_coordinate;
		vec.z_coordinate = vec1.x_coordinate * vec2.y_coordinate - vec1.y_coordinate * vec2.x_coordinate;
		return vec;
	}

	vec3D vectorIntersectPlane(vec3D& plane_p, vec3D& plane_n, vec3D& lineStart, vec3D& lineEnd, float& t) {
		plane_n = vectorNormalise(plane_n);
		float plane_d = -vectorDotProduct(plane_n, plane_p);
		float ad = vectorDotProduct(lineStart, plane_n);
		float bd = vectorDotProduct(lineEnd, plane_n);
		t = (-plane_d - ad) / (bd - ad);
		vec3D lineStartToEnd = vectorSubtract(lineEnd, lineStart);
		vec3D lineToIntersect = vectorMultiply(lineStartToEnd, t);
		return vectorAdd(lineStart, lineToIntersect);
	}

	int triangleClipAgainstPlane(vec3D plane_p, vec3D plane_n, triangle& in_triangle, triangle& out_triangle1, triangle& out_triangle2) {
		//Make sure plane normal is normal
		plane_n = vectorNormalise(plane_n);

		//Return signed shortest distance from point to plane, plane normal must be normalised
		auto distance = [&](vec3D& p) {
			vec3D n = vectorNormalise(p);
			return (plane_n.x_coordinate * p.x_coordinate +
				plane_n.y_coordinate * p.y_coordinate +
				plane_n.z_coordinate * p.z_coordinate -
				vectorDotProduct(plane_n, plane_p));
			};

		//Create two temporary storage arrays to classify points either side of plane 
		//If distance sign is positive, point lies on "inside" of plane
		vec3D* inside_points[3];
		vec3D* outside_points[3];
		vec2D* insideTexture[3];
		vec2D* outsideTexture[3];

		int insidePointCount = 0;
		int outsidePointCount = 0;
		int insideTextureCount = 0;
		int outsideTextureCount = 0;

		//Get signed distance of each point in triangle to plane
		float d0 = distance(in_triangle.points[0]);
		float d1 = distance(in_triangle.points[1]);
		float d2 = distance(in_triangle.points[2]);

		if (d0 >= 0) {
			inside_points[insidePointCount++] = &in_triangle.points[0];
			insideTexture[insideTextureCount++] = &in_triangle.textureCoordinates[0];
		}
		else {
			outside_points[outsidePointCount++] = &in_triangle.points[0];
			outsideTexture[outsideTextureCount++] = &in_triangle.textureCoordinates[0];
		}

		if (d1 >= 0) {
			inside_points[insidePointCount++] = &in_triangle.points[1];
			insideTexture[insideTextureCount++] = &in_triangle.textureCoordinates[1];
		}
		else {
			outside_points[outsidePointCount++] = &in_triangle.points[1];
			outsideTexture[outsideTextureCount++] = &in_triangle.textureCoordinates[1];
		}

		if (d2 >= 0) {
			inside_points[insidePointCount++] = &in_triangle.points[2];
			insideTexture[insideTextureCount++] = &in_triangle.textureCoordinates[2];
		}
		else {
			outside_points[outsidePointCount++] = &in_triangle.points[2];
			outsideTexture[outsideTextureCount++] = &in_triangle.textureCoordinates[2];
		}

		//Now classify triangle points, and break the input triangle into 
		//smaller output triangles if required. There are four possible outcomes...

		if (insidePointCount == 0) {
			//All points lie on th eoutside of plane, so clip whole triangle
			//It ceases to exist
			return 0; //No returned triangles are valid
		}

		if (insidePointCount == 3) {
			//All points lie on the inside of plane, so do nothing
			//and allow the tirangle to simply pass through 
			out_triangle1 = in_triangle;
			return 1; //Just the one returned original triangle is valid
		}

		if (insidePointCount == 1 && outsidePointCount == 2) {
			//Triangle should be clipped. As two points lie outside
			//the plane, the triangle simply becomes a smaller triangle
			//Copy appearance information to new triangle 
			out_triangle1.color = in_triangle.color;
			out_triangle1.sym = in_triangle.sym;

			//The inside point is valid, it is kept
			out_triangle1.points[0] = *inside_points[0];
			out_triangle1.textureCoordinates[0] = *insideTexture[0];


			//the two new points are at the locations where the
			//original sides of the triangle (lines) intersect with the plane
			float t = 0.0f;

			out_triangle1.points[1] = vectorIntersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[0], t);
			out_triangle1.textureCoordinates[1].u = t * (outsideTexture[0]->u - insideTexture[0]->u) + insideTexture[0]->u; 
			out_triangle1.textureCoordinates[1].v = t * (outsideTexture[0]->v - insideTexture[0]->v) + insideTexture[0]->v;
			out_triangle1.textureCoordinates[1].w = t * (outsideTexture[0]->w - insideTexture[0]->w) + insideTexture[0]->w;

			out_triangle1.points[2] = vectorIntersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[1], t);
			out_triangle1.textureCoordinates[2].u = t * (outsideTexture[1]->u - insideTexture[0]->u) + insideTexture[0]->u;
			out_triangle1.textureCoordinates[2].v = t * (outsideTexture[1]->v - insideTexture[0]->v) + insideTexture[0]->v;
			out_triangle1.textureCoordinates[2].w = t * (outsideTexture[1]->w - insideTexture[0]->w) + insideTexture[0]->w;

			return 1; //Return the newly formed single triangle
		}

		if (insidePointCount == 2 && outsidePointCount == 1) {
			//Triangle should be clipped. As two points lie inside the plane,
			//the clipped triangles becomes a "quad".We can represent a quad
			//with two new triangles 
			//Copy appearance information to new triangle 
			out_triangle1.color = in_triangle.color;
			out_triangle1.sym = in_triangle.sym;

			out_triangle2.color = in_triangle.color;
			out_triangle2.sym = in_triangle.sym;

			//The first triangle consists of the two inside points and a new 
			//point determined by the location where one side of the triangle
			//intersects with the plane 
			out_triangle1.points[0] = *inside_points[0];
			out_triangle1.points[1] = *inside_points[1];
			out_triangle1.textureCoordinates[0] = *insideTexture[0];
			out_triangle1.textureCoordinates[1] = *insideTexture[1];

			float t = 0.0f;
			out_triangle1.points[2] = vectorIntersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[0], t);
			out_triangle1.textureCoordinates[2].u = t * (outsideTexture[0]->u - insideTexture[0]->u) + insideTexture[0]->u;
			out_triangle1.textureCoordinates[2].v = t * (outsideTexture[0]->v - insideTexture[0]->v) + insideTexture[0]->v;
			out_triangle1.textureCoordinates[2].w = t * (outsideTexture[0]->w - insideTexture[0]->w) + insideTexture[0]->w;

			//the second triangle is composed of one of the inside points, a
			//new point determined by the intersection of the other side of the 
			//triangle and the plane, and the newly created point above
			out_triangle2.points[0] = *inside_points[1];
			out_triangle2.textureCoordinates[0] = *insideTexture[1];
			out_triangle2.points[1] = out_triangle1.points[2];
			out_triangle2.textureCoordinates[1] = out_triangle1.textureCoordinates[2];
			out_triangle2.points[2] = vectorIntersectPlane(plane_p, plane_n, *inside_points[1], *outside_points[0], t);
			out_triangle2.textureCoordinates[2].u = t * (outsideTexture[0]->u - insideTexture[1]->u) + insideTexture[1]->u;
			out_triangle2.textureCoordinates[2].v = t * (outsideTexture[0]->v - insideTexture[1]->v) + insideTexture[1]->v;
			out_triangle2.textureCoordinates[2].w = t * (outsideTexture[0]->w - insideTexture[1]->w) + insideTexture[1]->w;
			return 2; //Return two newly formed triangles which form a quad
		}
	}


	CHAR_INFO GetColour(float luminance) {
		short backgroundColor,
			foregroundColor;
		wchar_t sym;
		int pixel_bw = (int)(13.0f * luminance);

		switch (pixel_bw) {
		case 0:
			backgroundColor = BG_BLACK;
			foregroundColor = FG_BLACK;
			sym = PIXEL_SOLID;
			break;

			//changing the shaded portion of the triangle to a different color
			//furthest areas are set to darker colors
		case 1:
			backgroundColor = BG_BLACK;
			foregroundColor = FG_DARK_GREY;
			sym = PIXEL_QUARTER;
			break;
		case 2:
			backgroundColor = BG_BLACK;
			foregroundColor = FG_DARK_GREY;
			sym = PIXEL_HALF;
			break;
		case 3:
			backgroundColor = BG_BLACK;
			foregroundColor = FG_DARK_GREY;
			sym = PIXEL_THREEQUARTERS;
			break;
		case 4:
			backgroundColor = BG_BLACK;
			foregroundColor = FG_DARK_GREY;
			sym = PIXEL_SOLID;
			break;

			//mid regions are shaded to a grey
		case 5:
			backgroundColor = BG_DARK_GREY;
			foregroundColor = FG_GREY;
			sym = PIXEL_QUARTER;
			break;
		case 6:
			backgroundColor = BG_DARK_GREY;
			foregroundColor = FG_GREY;
			sym = PIXEL_HALF;
			break;
		case 7:
			backgroundColor = BG_DARK_GREY;
			foregroundColor = FG_GREY;
			sym = PIXEL_THREEQUARTERS;
			break;
		case 8:
			backgroundColor = BG_DARK_GREY;
			foregroundColor = FG_GREY;
			sym = PIXEL_SOLID;
			break;

			//closest regions are set to white
		case 9:
			backgroundColor = BG_GREY;
			foregroundColor = FG_WHITE;
			sym = PIXEL_QUARTER;
			break;
		case 10:
			backgroundColor = BG_GREY;
			foregroundColor = FG_WHITE;
			sym = PIXEL_HALF;
			break;
		case 11:
			backgroundColor = BG_GREY;
			foregroundColor = FG_WHITE;
			sym = PIXEL_THREEQUARTERS;
			break;
		case 12:
			backgroundColor = BG_GREY;
			foregroundColor = FG_WHITE;
			sym = PIXEL_SOLID;
			break;

		default:
			backgroundColor = BG_BLACK;
			foregroundColor = FG_BLACK;
			sym = PIXEL_SOLID;
		}

		CHAR_INFO c;
		c.Attributes = backgroundColor | foregroundColor;
		c.Char.UnicodeChar = sym;
		return c;
	}

	float* depthBuffer = nullptr;

public:
	bool OnUserCreate() override {
		
		depthBuffer = new float[ScreenWidth() * ScreenHeight()];

		meshCube.meshObject = {
		// SOUTH
			{ 0.0f, 0.0f, 0.0f, 1.0f,    0.0f, 1.0f, 0.0f, 1.0f,    1.0f, 1.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		0.0f, 0.0f, 1.0f,		1.0f, 0.0f, 1.0f,},
			{ 0.0f, 0.0f, 0.0f, 1.0f,    1.0f, 1.0f, 0.0f, 1.0f,    1.0f, 0.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		1.0f, 0.0f, 1.0f,		1.0f, 1.0f, 1.0f,},
			
			// EAST           																			   
			{ 1.0f, 0.0f, 0.0f, 1.0f,    1.0f, 1.0f, 0.0f, 1.0f,    1.0f, 1.0f, 1.0f, 1.0f,		0.0f, 1.0f, 1.0f,		0.0f, 0.0f, 1.0f,		1.0f, 0.0f, 1.0f,},
			{ 1.0f, 0.0f, 0.0f, 1.0f,    1.0f, 1.0f, 1.0f, 1.0f,    1.0f, 0.0f, 1.0f, 1.0f,		0.0f, 1.0f, 1.0f,		1.0f, 0.0f, 1.0f,		1.0f, 1.0f, 1.0f,},
			
			// NORTH           																			   
			{ 1.0f, 0.0f, 1.0f, 1.0f,    1.0f, 1.0f, 1.0f, 1.0f,    0.0f, 1.0f, 1.0f, 1.0f,		0.0f, 1.0f, 1.0f,		0.0f, 0.0f, 1.0f,		1.0f, 0.0f, 1.0f,},
			{ 1.0f, 0.0f, 1.0f, 1.0f,    0.0f, 1.0f, 1.0f, 1.0f,    0.0f, 0.0f, 1.0f, 1.0f,		0.0f, 1.0f, 1.0f,		1.0f, 0.0f, 1.0f,		1.0f, 1.0f, 1.0f,},
			
			// WEST            																			   
			{ 0.0f, 0.0f, 1.0f, 1.0f,    0.0f, 1.0f, 1.0f, 1.0f,    0.0f, 1.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		0.0f, 0.0f, 1.0f,		1.0f, 0.0f, 1.0f,},
			{ 0.0f, 0.0f, 1.0f, 1.0f,    0.0f, 1.0f, 0.0f, 1.0f,    0.0f, 0.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		1.0f, 0.0f, 1.0f,		1.0f, 1.0f, 1.0f,},
			
			// TOP             																			   
			{ 0.0f, 1.0f, 0.0f, 1.0f,    0.0f, 1.0f, 1.0f, 1.0f,    1.0f, 1.0f, 1.0f, 1.0f,		0.0f, 1.0f, 1.0f,		0.0f, 0.0f, 1.0f,		1.0f, 0.0f, 1.0f,},
			{ 0.0f, 1.0f, 0.0f, 1.0f,    1.0f, 1.0f, 1.0f, 1.0f,    1.0f, 1.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		1.0f, 0.0f, 1.0f,		1.0f, 1.0f, 1.0f,},
			
			// BOTTOM          																			  
			{ 1.0f, 0.0f, 1.0f, 1.0f,    0.0f, 0.0f, 1.0f, 1.0f,    0.0f, 0.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		0.0f, 0.0f, 1.0f,		1.0f, 0.0f, 1.0f,},
			{ 1.0f, 0.0f, 1.0f, 1.0f,    0.0f, 0.0f, 0.0f, 1.0f,    1.0f, 0.0f, 0.0f, 1.0f,		0.0f, 1.0f, 1.0f,		1.0f, 0.0f, 1.0f,		1.0f, 1.0f, 1.0f,},
		};
		
		spriteTexture1 = new olcSprite(L"minijario.spr");

		//meshCube.loadFromObjectFile("weirdCube.obj");
		//Generating projection for meshObject utilzing matrix from matrixStructre
		matrixProjection = matrixMakeProjection(90.0f, (float)ScreenHeight() / (float)ScreenWidth(), 0.1f, 1000.0f);

		return true;
	}

	bool OnUserUpdate(float elapsedTime) override {

		if (GetKey(VK_UP).bHeld) {
			camera.y_coordinate += 8.0f * elapsedTime;
		}

		if (GetKey(VK_DOWN).bHeld) {
			camera.y_coordinate -= 8.0f * elapsedTime;
		}

		if (GetKey(VK_LEFT).bHeld) {
			camera.x_coordinate -= 8.0f * elapsedTime;
		}

		if (GetKey(VK_RIGHT).bHeld) {
			camera.x_coordinate += 8.0f * elapsedTime;
		}

		vec3D forward = vectorMultiply(lookDirection, 8.0f * elapsedTime);

		if (GetKey(L'W').bHeld) {
			camera = vectorAdd(camera, forward);
		}

		if (GetKey(L'S').bHeld) {
			camera = vectorSubtract(camera, forward);
		}

		if (GetKey(L'A').bHeld) {
			yaw -= 2.0f * elapsedTime;
		}

		if (GetKey(L'D').bHeld) {
			yaw += 2.0f * elapsedTime;
		}

		//populate the screen utilizing the given paraeters
		//carrying over from the ConcstructConsole function.
		//PIXEL_SOLID: Display a pixel
		//FG_{color}: Change foreground to specified color
		Fill(0, 0, ScreenWidth(), ScreenHeight(), PIXEL_SOLID, FG_BLACK);

		matrixStructure matrixZCoordinateRotation, matrixXCoordinateRotation;
		//matrixThetaRotation += 1.0f * elapsedTime;

		matrixZCoordinateRotation = matrixMakeRotationZaxis(matrixThetaRotation * 0.5f);
		matrixXCoordinateRotation = matrixMakeRotationXaxis(matrixThetaRotation);

		matrixStructure matrixTranslations;
		matrixTranslations = matrixMakeTranslation(0.0f, 0.0f, 5.0f);

		matrixStructure	matrixWorld;
		matrixWorld = matrixMakeIdentity();
		matrixWorld = matrixMultiplyMatrix(matrixZCoordinateRotation, matrixXCoordinateRotation);
		matrixWorld = matrixMultiplyMatrix(matrixWorld, matrixTranslations);

		vec3D vUp = { 0, 1, 0 };
		vec3D target = { 0, 0, 1 };
		matrixStructure matrixCameraRotation = matrixMakeRotationYaxis(yaw);
		lookDirection = matrixMultiplyVector(matrixCameraRotation, target);
		target = vectorAdd(camera, lookDirection);

		matrixStructure matrixCamera = matrixPointAt(camera, target, vUp);

		//Make view matrix from the camera
		matrixStructure matrixView = matrixQuickInverse(matrixCamera);

		std::vector<triangle> vecTrianglesToRaster;

		//draw triangle
		for (auto drawnTriangle : meshCube.meshObject) {
			triangle triangleProjection, triangleTransformed, triangleViewed;

			triangleTransformed.points[0] = matrixMultiplyVector(matrixWorld, drawnTriangle.points[0]);
			triangleTransformed.points[1] = matrixMultiplyVector(matrixWorld, drawnTriangle.points[1]);
			triangleTransformed.points[2] = matrixMultiplyVector(matrixWorld, drawnTriangle.points[2]);
			triangleTransformed.textureCoordinates[0] = drawnTriangle.textureCoordinates[0];
			triangleTransformed.textureCoordinates[1] = drawnTriangle.textureCoordinates[1];
			triangleTransformed.textureCoordinates[2] = drawnTriangle.textureCoordinates[2];

			//Calculating the triangle normals
			vec3D triangleNormals, line1, line2;

			//get line from either side of the triangle
			line1 = vectorSubtract(triangleTransformed.points[1], triangleTransformed.points[0]);
			line2 = vectorSubtract(triangleTransformed.points[2], triangleTransformed.points[0]);

			//Tkae the cross product of the lines to get the normal of the triangles surface
			triangleNormals = vectorCrossProduct(line1, line2);

			//You must, usually, normalise the normal
			triangleNormals = vectorNormalise(triangleNormals);

			//Get the ray from the triangles to the camera
			vec3D cameraRay = vectorSubtract(triangleTransformed.points[0], camera);

			//If a ray is aligned with a normal, the the triangle is visible
			if (vectorDotProduct(triangleNormals, cameraRay) < 0.0f) {
				//Illuminating the object
				vec3D lightDirection = { 0.0f, 1.0f, -1.0f };
				lightDirection = vectorNormalise(lightDirection);

				//Checking the alignment of the light direction and the triangle surface normals
				float dotProduct = max(0.1f, vectorDotProduct(lightDirection, triangleNormals));

				//selecting console colors for shading
				CHAR_INFO c = GetColour(dotProduct);
				triangleTransformed.color = c.Attributes;
				triangleTransformed.sym = c.Char.UnicodeChar;

				//Convert from World Space --> View Space 
				triangleViewed.points[0] = matrixMultiplyVector(matrixView, triangleTransformed.points[0]);
				triangleViewed.points[1] = matrixMultiplyVector(matrixView, triangleTransformed.points[1]);
				triangleViewed.points[2] = matrixMultiplyVector(matrixView, triangleTransformed.points[2]);
				triangleViewed.sym = triangleTransformed.sym;
				triangleViewed.color = triangleTransformed.color;
				triangleViewed.textureCoordinates[0] = triangleTransformed.textureCoordinates[0];
				triangleViewed.textureCoordinates[1] = triangleTransformed.textureCoordinates[1];
				triangleViewed.textureCoordinates[2] = triangleTransformed.textureCoordinates[2];

				//Clip Viewed Triangle against near plane, this could form two additonal triangles
				int clippedTriangles = 0;
				triangle clipped[2];
				clippedTriangles = triangleClipAgainstPlane({ 0.0f, 0.0f, 0.1f }, { 0.0f, 0.0f, 1.0f }, triangleViewed, clipped[0], clipped[1]);

				for (int n = 0; n < clippedTriangles; n++) {
					//Projecting the triangles from 3D --> 2D
					triangleProjection.points[0] = matrixMultiplyVector(matrixProjection, clipped[n].points[0]);
					triangleProjection.points[1] = matrixMultiplyVector(matrixProjection, clipped[n].points[1]);
					triangleProjection.points[2] = matrixMultiplyVector(matrixProjection, clipped[n].points[2]);
					triangleProjection.color = clipped[n].color;
					triangleProjection.sym = clipped[n].sym;
					triangleProjection.textureCoordinates[0] = clipped[n].textureCoordinates[0];
					triangleProjection.textureCoordinates[1] = clipped[n].textureCoordinates[1];
					triangleProjection.textureCoordinates[2] = clipped[n].textureCoordinates[2];


					triangleProjection.textureCoordinates[0].u = triangleProjection.textureCoordinates[0].u / triangleProjection.points[0].w;
					triangleProjection.textureCoordinates[1].u = triangleProjection.textureCoordinates[1].u / triangleProjection.points[1].w;
					triangleProjection.textureCoordinates[2].u = triangleProjection.textureCoordinates[2].u / triangleProjection.points[2].w;

					triangleProjection.textureCoordinates[0].v = triangleProjection.textureCoordinates[0].v / triangleProjection.points[0].w;
					triangleProjection.textureCoordinates[1].v = triangleProjection.textureCoordinates[1].v / triangleProjection.points[1].w;
					triangleProjection.textureCoordinates[2].v = triangleProjection.textureCoordinates[2].v / triangleProjection.points[2].w;

					triangleProjection.textureCoordinates[0].w = 1.0f / triangleProjection.points[0].w;
					triangleProjection.textureCoordinates[1].w = 1.0f / triangleProjection.points[1].w;
					triangleProjection.textureCoordinates[2].w = 1.0f / triangleProjection.points[2].w;

					//Scale into view, we moved the normalising into cartesian space
					//out of the matrix.vector function; it must be done manually
					triangleProjection.points[0] = vectorDivide(triangleProjection.points[0], triangleProjection.points[0].w);
					triangleProjection.points[1] = vectorDivide(triangleProjection.points[1], triangleProjection.points[1].w);
					triangleProjection.points[2] = vectorDivide(triangleProjection.points[2], triangleProjection.points[2].w);

					// X/Y are inverted so put them back
					triangleProjection.points[0].x_coordinate *= -1.0f;
					triangleProjection.points[1].x_coordinate *= -1.0f;
					triangleProjection.points[2].x_coordinate *= -1.0f;
					triangleProjection.points[0].y_coordinate *= -1.0f;
					triangleProjection.points[1].y_coordinate *= -1.0f;
					triangleProjection.points[2].y_coordinate *= -1.0f;

					//offset verticies into visible normalised space
					vec3D offsetView = { 1, 1, 0 };
					triangleProjection.points[0] = vectorAdd(triangleProjection.points[0], offsetView);
					triangleProjection.points[1] = vectorAdd(triangleProjection.points[1], offsetView);
					triangleProjection.points[2] = vectorAdd(triangleProjection.points[2], offsetView);
					triangleProjection.points[0].x_coordinate *= 0.5f * (float)ScreenWidth();
					triangleProjection.points[0].y_coordinate *= 0.5f * (float)ScreenHeight();
					triangleProjection.points[1].x_coordinate *= 0.5f * (float)ScreenWidth();
					triangleProjection.points[1].y_coordinate *= 0.5f * (float)ScreenHeight();
					triangleProjection.points[2].x_coordinate *= 0.5f * (float)ScreenWidth();
					triangleProjection.points[2].y_coordinate *= 0.5f * (float)ScreenHeight();

					vecTrianglesToRaster.push_back(triangleProjection);
				}
			}
		}

		//a lamdba is being utilized with the sort method to arrange triangles such that the furthest are loaded first
		//whilist the closest are loaded last, on the terminal. A temporary solution to midigate clipping issues whilist 
		//loading larger objects
		sort(vecTrianglesToRaster.begin(), vecTrianglesToRaster.end(), [](triangle& t1, triangle& t2) {
			float z1 = (t1.points[0].z_coordinate + t1.points[1].z_coordinate + t1.points[2].z_coordinate) / 3.0f;
			float z2 = (t2.points[0].z_coordinate + t2.points[1].z_coordinate + t2.points[2].z_coordinate) / 3.0f;
			return z1 > z2;
			});

		Fill(0, 0, ScreenWidth(), ScreenHeight(), PIXEL_SOLID, FG_BLACK);

		for (int i = 0; i < ScreenWidth() * ScreenHeight(); i++)
			depthBuffer[i] = 0.0f;

		// Loop through all transformed, viewed, projected, and sorted triangles
		for (auto& triToRaster : vecTrianglesToRaster) {
			// Clip triangles against all four screen edges, this could yield
			// a bunch of triangles, so create a queue that we traverse to 
			//  ensure we only test new triangles generated against planes
			triangle clipped[2];
			std::list<triangle> listTriangles;

			// Add initial triangle
			listTriangles.push_back(triToRaster);
			int nNewTriangles = 1;

			for (int p = 0; p < 4; p++) {
				int nTrisToAdd = 0;
				while (nNewTriangles > 0) {
					// Take triangle from front of queue
					triangle test = listTriangles.front();
					listTriangles.pop_front();
					nNewTriangles--;

					// Clip it against a plane. We only need to test each 
					// subsequent plane, against subsequent new triangles
					// as all triangles after a plane clip are guaranteed
					// to lie on the inside of the plane. I like how this
					// comment is almost completely and utterly justified
					switch (p) {
					case 0:	nTrisToAdd = triangleClipAgainstPlane({ 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, test, clipped[0], clipped[1]); break;
					case 1:	nTrisToAdd = triangleClipAgainstPlane({ 0.0f, (float)ScreenHeight() - 1, 0.0f }, { 0.0f, -1.0f, 0.0f }, test, clipped[0], clipped[1]); break;
					case 2:	nTrisToAdd = triangleClipAgainstPlane({ 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, test, clipped[0], clipped[1]); break;
					case 3:	nTrisToAdd = triangleClipAgainstPlane({ (float)ScreenWidth() - 1, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, test, clipped[0], clipped[1]); break;
					}

					// Clipping may yield a variable number of triangles, so
					// add these new ones to the back of the queue for subsequent
					// clipping against next planes
					for (int w = 0; w < nTrisToAdd; w++)
						listTriangles.push_back(clipped[w]);
				}
				nNewTriangles = listTriangles.size();
			}


			// Draw the transformed, viewed, clipped, projected, sorted, clipped triangles
			for (auto& t : listTriangles) {
				texturedTriangle(
					t.points[0].x_coordinate, t.points[0].y_coordinate, t.textureCoordinates[0].u, t.textureCoordinates[0].v, t.textureCoordinates[0].w,    
					t.points[1].x_coordinate, t.points[1].y_coordinate, t.textureCoordinates[1].u, t.textureCoordinates[1].v, t.textureCoordinates[1].w,
					t.points[2].x_coordinate, t.points[2].y_coordinate, t.textureCoordinates[2].u, t.textureCoordinates[2].v, t.textureCoordinates[2].w,
					spriteTexture1);
				//FillTriangle(t.points[0].x_coordinate, t.points[0].y_coordinate, t.points[1].x_coordinate, t.points[1].y_coordinate, t.points[2].x_coordinate, t.points[2].y_coordinate, t.sym, t.color);
				DrawTriangle(t.points[0].x_coordinate, t.points[0].y_coordinate, t.points[1].x_coordinate, t.points[1].y_coordinate, t.points[2].x_coordinate, t.points[2].y_coordinate, PIXEL_SOLID, FG_WHITE);
			}
		}
		return true;
	}

	void texturedTriangle(int x1, int y1, float u1, float v1, float w1,
						  int x2, int y2, float u2, float v2, float w2,
						  int x3, int y3, float u3, float v3, float w3,
						  olcSprite* texture) {
		if (y2 < y1) {
			std::swap(y1, y2);
			std::swap(x1, x2);
			std::swap(u1, u2);
			std::swap(v1, v2);
			std::swap(w1, w2);
		}

		if (y3 < y1) {
			std::swap(y1, y3);
			std::swap(x1, x3);
			std::swap(u1, u3);
			std::swap(v1, v3);
			std::swap(w1, w3);
		}

		if (y3 < y2) {
			std::swap(y2, y3);
			std::swap(x2, x3);
			std::swap(u2, u3);
			std::swap(v2, v3);
			std::swap(w2, w3);
		}

		int dy1 = y2 - y1;
		int dx1 = x2 - x1;
		float dv1 = v2 - v1;
		float du1 = u2 - u1;
		float dw1 = w2 - w1;

		int dy2 = y3 - y1;
		int dx2 = x3 - x1;
		float dv2 = v3 - v1;
		float du2 = u3 - u1;
		float dw2 = w3 - w1;

		float tex_u = 0.0f,
			tex_v = 0.0f,
			tex_w = 0.0f;

		float dax_step = 0.0f,
			dbx_step = 0.0f,
			du1_step = 0.0f,
			du2_step = 0.0f,
			dv1_step = 0.0f,
			dv2_step = 0.0f,
			dw1_step = 0.0f,
			dw2_step = 0.0f;

		if (dy1) {
			dax_step = dx1 / (float)abs(dy1);
		}
		if (dy2) {
			dbx_step = dx2 / (float)abs(dy2);
		}

		if (dy1) {
			du1_step = du1 / (float)abs(dy1);
		}
		if (dy1) {
			dv1_step = dv1 / (float)abs(dy1);
		}
		if (dy1) {
			dw1_step = dw1 / (float)abs(dy1);
		}

		if (dy2) {
			du2_step = du2 / (float)abs(dy2);
		}
		if (dy2) {
			dv2_step = dv2 / (float)abs(dy2);
		}
		if (dy2) {
			dw2_step = dw2 / (float)abs(dy2);
		}

		if (dy1) {
			for (int i = y1; i < y2; i++) {
				int ax = x1 + (float)(i - y1) * dax_step;
				int bx = x1 + (float)(i - y1) * dbx_step;

				float tex_su = u1 + (float)(i - y1) * du1_step;
				float tex_sv = v1 + (float)(i - y1) * dv1_step;
				float tex_sw = w1 + (float)(i - y1) * dw1_step;

				float tex_eu = u1 + (float)(i - y1) * du2_step;
				float tex_ev = v1 + (float)(i - y1) * dv2_step;
				float tex_ew = w1 + (float)(i - y1) * dw2_step;

				if (ax > bx) {
					std::swap(ax, bx);
					std::swap(tex_su, tex_eu);
					std::swap(tex_sv, tex_ev);
					std::swap(tex_sw, tex_ew);
				}

				tex_u = tex_su;
				tex_v = tex_sv;
				tex_w = tex_sw;

				float texelStep = 1.0f / ((float)(bx - ax));
				float t = 0.0f;

				for (int j = ax; j < bx; j++) {
					tex_u = (1.0f - t) * tex_su + t * tex_eu;
					tex_v = (1.0f - t) * tex_sv + t * tex_ev;
					tex_w = (1.0f - t) * tex_sw + t * tex_ew;
					if (tex_w > depthBuffer[i * ScreenWidth() + j]) {
						Draw(j, i, texture->SampleGlyph(tex_u / tex_w, tex_v / tex_w), texture->SampleColour(tex_u / tex_w, tex_v / tex_w));
						depthBuffer[i * ScreenWidth() + j] = tex_w;
					}
					t += texelStep;
				}
			}
		}
			dy1 = y3 - y2;
			dx1 = x3 - x2;
			dv1 = v3 - v2;
			du1 = u3 - u2;
			dw1 = w3 - w2;

			if (dy1) {
				dax_step = dx1 / (float)abs(dy1);
			}
			if (dy2) {
				dbx_step = dx2 / (float)abs(dy2);
			}
			
			du1_step = 0, dv1_step = 0, dw1_step = 0;
			if (dy1) {
				du1_step = du1 / (float)abs(dy1);
			}
			if (dy1) {
				dv1_step = dv1 / (float)abs(dy1);
			}
			if (dy1) {
				dw1_step = dw1 / (float)abs(dy1);
			}

			if(dy1){
				for (int i = y2; i < y3; i++) {
					int ax = x2 + (float)(i - y2) * dax_step;
					int bx = x1 + (float)(i - y1) * dbx_step;

					float tex_su = u2 + (float)(i - y2) * du1_step;
					float tex_sv = v2 + (float)(i - y2) * dv1_step;
					float tex_sw = w2 + (float)(i - y2) * dw1_step;

					float tex_eu = u1 + (float)(i - y1) * du2_step;
					float tex_ev = v1 + (float)(i - y1) * dv2_step;
					float tex_ew = w1 + (float)(i - y1) * dw2_step;

					if (ax > bx) {
						std::swap(ax, bx);
						std::swap(tex_su, tex_eu);
						std::swap(tex_sv, tex_ev);
						std::swap(tex_sw, tex_ew);
					}

					tex_u = tex_su;
					tex_v = tex_sv;
					tex_w = tex_sw;

					float texelStep = 1.0f / ((float)(bx - ax));
					float t = 0.0f;

					for (int j = ax; j < bx; j++) {
						tex_u = (1.0f - t) * tex_su + t * tex_eu;
						tex_v = (1.0f - t) * tex_sv + t * tex_ev;
						tex_w = (1.0f - t) * tex_sw + t * tex_ew;
						if (tex_w > depthBuffer[i * ScreenWidth() + j]) {
							Draw(j, i, texture->SampleGlyph(tex_u / tex_w, tex_v / tex_w), texture->SampleColour(tex_u / tex_w, tex_v / tex_w));
							depthBuffer[i * ScreenWidth() + j] = tex_w;
						}
						t += texelStep;
					}
				}

			}
	}

};

int main() {
	olcEngine3D demo;


	//There are issues where the window doesnt load properly due to the parameters that are fed to the ConstructConsole method
	//for easier access and editting, below are the parameters for each field within the ConstructConsole method
	
	//ConstructConsole(screenWidth, screenHeight, fontW, fontH)
	//screenWidth: The amount of character columns the console can have
	//screenHeight: The amount of character rows the console can have 
	//fontW: How wide each character cell is, in screen pixels
	//fontH: How tall each character cell is, in screen pixels

	//======= NOTICE =======
	//By reducing the values of fontW and fontH, you can increase the sizes of screenWidth and screenHeight
	//as each cell takes less space on the screen. 
	//If the fontW and fontH sizes are increase, screenWidth and screenHeight shrink as each cell takes more space
	//resulting in a smaller usable space.

	if (demo.ConstructConsole(256, 256, 2, 2)) {
		demo.Start();
	}
	else {
		std::cout << "Issue Occured Whilist Starting Program, Now Terminating\n";
		exit(0);
	}


	return 0;
}