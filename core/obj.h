/*
	Created by Matt Hartley on 20/12/2026.
	Copyright 2026 GiantJelly. All rights reserved.
*/

#ifndef __CORE_OBJ_HEADER__
#define __CORE_OBJ_HEADER__


#include "core.h"
#include "core/sys.h"


#ifdef CORE_IMPL


#ifndef CORE_ALLOC
#	define OBJ_ALLOC obj_alloc_memory
#else
#	define OBJ_ALLOC CORE_ALLOC
#endif
#ifndef CORE_FREE
#	define OBJ_FREE obj_free_memory
#else
#	define OBJ_FREE CORE_FREE
#endif


typedef struct {
	char* data;
	size_t dataSize;
	int parseCursor;
	char* cursor;
	bool eof;
} obj_parser_t;

typedef struct {
	char* name;
	vec3_t ka;
	vec3_t kd;
	vec3_t ks;
	float ns;
	float d;
	float tr;
	vec3_t tf;
	float ni;
	int illum;
	char* mapKa;
	char* mapKd;
	char* mapKs;
	char* mapNs;
	char* mapD;
	char* mapBump;
	char* mapDisp;
	char* mapStencil;
} obj_material_t;

typedef struct {
	int vertexIndex;
	int normalIndex;
	int texcoordIndex;
} obj_index_t;

typedef struct {
	char* name;
	// vec3_t* vertices;
	// vec3_t* normals;
	// vec2_t* texcoords;
	obj_index_t* indices;

	// int numVertices;
	// int numNormals;
	// int numTexcoords;
	int numIndices;
	obj_material_t* material;
} obj_mesh_t;

typedef struct {
	vec3_t* vertices;
	vec3_t* normals;
	vec2_t* texcoords;
	int vertexCount;
	int normalCount;
	int texcoordCount;
	obj_mesh_t* meshes;
	int meshCount;
} obj_model_t;


void* obj_alloc_memory(size_t size)
{
	void* p = malloc(size);
	return p;
}

void obj_free_memory(void* p)
{
	free(p);
}

bool obj_valid_token_char(char c)
{
	// if ((p->cursor-p->data) < p->dataSize) {
		if (
			(c>='a' && c<='z') ||
			(c>='A' && c<='Z') ||
			(c>='0' && c<='9') ||
			c == '_' ||
			c == '-' ||
			c == '.' ||
			c == '/'
		) {
			return TRUE;
		}
	// }

	return FALSE;
}

bool obj_is_newline_char(char c)
{
	if (c == '\n' || c == '\r') {
		return TRUE;
	}

	return FALSE;
}

bool obj_is_space_char(char c)
{
	if (obj_is_newline_char(c) || c == ' ') {
		return TRUE;
	}

	return FALSE;
}

bool obj_step_cursor(obj_parser_t* p)
{
	++p->cursor;
	if ((p->cursor-p->data) >= p->dataSize) {
		p->eof = TRUE;
		return FALSE;
	}

	return TRUE;
}

char* obj_read_token(obj_parser_t* p)
{
	if (!*p->cursor || (p->cursor-p->data) >= p->dataSize) {
		p->eof = TRUE;
		return NULL;
	}

	if (obj_is_newline_char(*p->cursor)) {
		// ++p->cursor;
		// if (obj_is_newline_char(*p->cursor)) {
		// 	++p->cursor;
		// }
		return NULL;
	}

	while (!obj_valid_token_char(*p->cursor)) {
		// ++p->cursor;
		if (!obj_step_cursor(p)) {
			break;
		}
	}
	
	char* start = p->cursor;
	// char* str = start;

	while (obj_valid_token_char(*p->cursor)) {
		// ++str;
		if (!obj_step_cursor(p)) {
			break;
		}
	}

	// if (!*str) {
	// 	p->eof = TRUE;
	// }

	char* token = strstore(strsubstr(start, 0, p->cursor-start));

	// parser->parseCursor = str - parser->data;
	// p->cursor = str;

	return token;
}

void obj_next_line(obj_parser_t* p)
{
	while (!obj_is_newline_char(*p->cursor)) {
		if (!obj_step_cursor(p)) {
			return;
		}
	}

	obj_step_cursor(p);
}

void* obj_load_file(char* path, size_t* sizeOut)
{
	file_t fd = sys_open(path);
	if (!fd) {
		return NULL;
	}

	stat_t info = sys_fstat(fd);
	void* data = obj_alloc_memory(info.size);
	sys_read(fd, 0, data, info.size);
	sys_close(fd);

	*sizeOut = info.size;
	return data;
}

obj_material_t* obj_find_material(obj_material_t* mats, int matCount, char* name)
{
	for (int i=0; i<matCount; ++i) {
		if (strcompare(mats[i].name, name)) {
			return mats + i;
		}
	}

	return NULL;
}

obj_material_t* obj_load_mtl(char* file, char* dir, int* countOut)
{
	size_t size;
	char* filepath = strformat("%s/%s", dir, file);
	void* mtlData = obj_load_file(filepath, &size);
	if (!mtlData) {
		sys_print_err("Failed to load MTL file: ");
		sys_print_err(filepath);
		sys_print_err("\n");
		return NULL;
	}

	obj_parser_t parser = {
		.data = mtlData,
		.cursor = mtlData,
		.dataSize = size
	};

	int mtlCount = 0;

	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		
		if (strcompare(token, "newmtl")) {
			// char* name = obj_read_token(&parser);
			++mtlCount;
		}

		obj_next_line(&parser);
	}

	if (!mtlCount) {
		return NULL;
	}
	obj_material_t* mats = obj_alloc_memory(sizeof(obj_material_t) * mtlCount);
	int matIndex = 0;

	parser = (obj_parser_t){
		.data = mtlData,
		.cursor = mtlData,
		.dataSize = size
	};

	obj_material_t* mat = mats;

	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		
		if (strcompare(token, "newmtl")) {
			mat = mats + matIndex;
			++matIndex;
			char* name = obj_read_token(&parser);
			mat->name = name;
		}

		if (strcompare(token, "Ka")) {
			mat->ka = vec3(
				atof(obj_read_token(&parser)),
				atof(obj_read_token(&parser)),
				atof(obj_read_token(&parser))
			);
		}
		if (strcompare(token, "Kd")) {
			mat->kd = vec3(
				atof(obj_read_token(&parser)),
				atof(obj_read_token(&parser)),
				atof(obj_read_token(&parser))
			);
		}
		if (strcompare(token, "Ks")) {
			mat->ks = vec3(
				atof(obj_read_token(&parser)),
				atof(obj_read_token(&parser)),
				atof(obj_read_token(&parser))
			);
		}
		if (strcompare(token, "Ns")) {
			mat->ns = atof(obj_read_token(&parser));
		}
		if (strcompare(token, "d")) {
			mat->d = atof(obj_read_token(&parser));
		}
		if (strcompare(token, "Tr")) {
			mat->tr = atof(obj_read_token(&parser));
		}
		if (strcompare(token, "Tf")) {
			// ignore, weird to parse
		}
		if (strcompare(token, "Ni")) {
			mat->ni = atof(obj_read_token(&parser));
		}
		if (strcompare(token, "illum")) {
			mat->illum = atoi(obj_read_token(&parser));
		}

		// TODO: if any of these have optional parameters it will just break.
		// Parse options fully based on this https://en.wikipedia.org/wiki/Wavefront_.obj_file
		if (strcompare(token, "map_Ka")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapKa = imageFile;
		}
		if (strcompare(token, "map_Kd")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapKd = imageFile;
		}
		if (strcompare(token, "map_Ks")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapKs = imageFile;
		}
		if (strcompare(token, "map_Ns")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapNs = imageFile;
		}
		if (strcompare(token, "map_d")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapD = imageFile;
		}
		if (strcompare(token, "map_bump") || strcompare(token, "bump")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapBump = imageFile;
		}
		if (strcompare(token, "disp")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapDisp = imageFile;
		}
		if (strcompare(token, "decal")) {
			char* imageFile = obj_read_token(&parser);
			imageFile = strstore(strformat("%s/%s", dir, imageFile));
			mat->mapStencil = imageFile;
		}

		obj_next_line(&parser);
	}

	*countOut = mtlCount;

	return mats;
}

obj_model_t load_obj(char* path)
{
	size_t dataSize;
	void* data = obj_load_file(path, &dataSize);
	if (!data) {
		sys_print_err("Failed to load OBJ file: ");
		sys_print_err(path);
		sys_print_err("\n");
	}

	// TODO: Non buffer version of split
	// char* split[MAX_PATH_LENGTH];
	// int splitSize = strsplit(split, MAX_PATH_LENGTH, path, "/");
	// char* lastPartLoc = strfind(path, split[splitSize-1]);
	// char* dir = strstore(strsubstr(path, 0, lastPartLoc-path-1));
	// print("dir %s \n", dir);
	// print("dir %s \n", dirname(path));

	// char* str = strstore("./assets/test/dragon.obj");
	// print("dir %s \n", dirname(str));

	char* dir = sys_file_dir(path);

	// obj_model_t model = {0};
	obj_mesh_t* meshes = NULL;
	int meshCount = 0;
	
	obj_parser_t parser = {
		.data = data,
		.cursor = data,
		.dataSize = dataSize
	};

	print("Loading obj... \n");

	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		// print("token: %s \n", token);

		if (strcompare(token, "usemtl")) {
			++meshCount;
		}

		obj_next_line(&parser);
	}

	if (!meshCount) {
		meshCount = 1;
	}
	meshes = OBJ_ALLOC(sizeof(obj_mesh_t) * meshCount);
	// currentMesh = meshes;
	// int meshIndex = 0;

	obj_mesh_t* currentMesh = meshes;

	parser = (obj_parser_t){
		.data = data,
		.cursor = data,
		.dataSize = dataSize
	};

	obj_material_t* mats = NULL;
	int matCount = 0;
	vec3_t* vertices;
	vec3_t* normals;
	vec2_t* texcoords;
	int vertexCount = 0;
	int normalCount = 0;
	int texcoordCount = 0;
	int vertexIndex = 0;
	int normalIndex = 0;
	int texcoordIndex = 0;
	int meshIndex = 0;

	// Precomputer how many elements in each array
	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		// print("token: %s \n", token);

		if (strcompare(token, "mtllib")) {
			char* filename = obj_read_token(&parser);
			// file_t file = sys_open(filename)
			mats = obj_load_mtl(filename, dir, &matCount);
		}

		if (strcompare(token, "usemtl")) {
			currentMesh = meshes + meshIndex;
			++meshIndex;
		}

		// if (strcompare(token, "o")) {
		// 	char* name = obj_read_token(&parser);
		// 	currentMesh = meshes + meshIndex;
		// 	++meshIndex;
		// 	currentMesh->name = name;
		// }

		if (strcompare(token, "v")) {
			++vertexCount;
		}

		if (strcompare(token, "vt")) {
			++texcoordCount;
		}

		if (strcompare(token, "vn")) {
			++normalCount;
		}

		if (currentMesh) {
			if (strcompare(token, "f")) {
				char* index = obj_read_token(&parser);
				int numIndices = 1;
				while (index) {
					index = obj_read_token(&parser);
					++numIndices;
				}

				currentMesh->numIndices += (numIndices-2)*3;
			}
		}

		obj_next_line(&parser);
	}

	vertices = OBJ_ALLOC(sizeof(vec3_t) * vertexCount);
	normals = OBJ_ALLOC(sizeof(vec3_t) * normalCount);
	texcoords = OBJ_ALLOC(sizeof(vec2_t) * texcoordCount);

	for (int i=0; i<meshCount; ++i) {
		// meshes[i].vertices = OBJ_ALLOC(sizeof(vec3_t)*meshes[i].numVertices);
		// meshes[i].normals = OBJ_ALLOC(sizeof(vec3_t)*meshes[i].numNormals);
		// meshes[i].texcoords = OBJ_ALLOC(sizeof(vec2_t)*meshes[i].numTexcoords);
		meshes[i].indices = OBJ_ALLOC(sizeof(obj_index_t)*meshes[i].numIndices);

		// meshes[i].numVertices = 0;
		// meshes[i].numNormals = 0;
		// meshes[i].numTexcoords = 0;
		meshes[i].numIndices = 0;
	}

	// Parse again to store data
	parser = (obj_parser_t){
		.data = data,
		.cursor = data,
		.dataSize = dataSize
	};

	meshIndex = 0;
	currentMesh = meshes;

	obj_index_t preDataOffset = {0};

	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		// print("token: %s \n", token);

		// if (strcompare(token, "o")) {
		// 	// Start of object definition
		// 	char* name = obj_read_token(&parser);

		// 	// print("object %s \n", name);

		// 	if (currentMesh) {
		// 		preDataOffset.vertexIndex += currentMesh->numVertices;
		// 		preDataOffset.normalIndex += currentMesh->numNormals;
		// 		preDataOffset.texcoordIndex += currentMesh->numTexcoords;
		// 	}

		// 	currentMesh = meshes + meshIndex;
		// 	++meshIndex;
		// 	// print("%s \n", currentMesh->name);
		// }

		if (strcompare(token, "usemtl")) {
			char* name = obj_read_token(&parser);
			currentMesh = meshes + meshIndex;
			++meshIndex;

			obj_material_t* mat = obj_find_material(mats, matCount, name);
			currentMesh->material = mat;
		}

		if (strcompare(token, "v")) {
			// Start of vertex position
			float f0 = atof(obj_read_token(&parser));
			float f1 = atof(obj_read_token(&parser));
			float f2 = atof(obj_read_token(&parser));

			// print("vertex %f, %f, %f \n", f0, f1, f2);
			vertices[vertexIndex++] = vec3(f0, f1, f2);
		}

		if (strcompare(token, "vt")) {
			// Start of vertex texcoord
			float t0 = atof(obj_read_token(&parser));
			float t1 = atof(obj_read_token(&parser));

			// print("texcoord %f, %f \n", t0, t1);
			texcoords[texcoordIndex++] = vec2(t0, t1);
		}

		if (strcompare(token, "vn")) {
			// Start of vertex normal
			float n0 = atof(obj_read_token(&parser));
			float n1 = atof(obj_read_token(&parser));
			float n2 = atof(obj_read_token(&parser));

			// print("normal %f, %f, %f \n", n0, n1, n2);
			normals[normalIndex++] = vec3(n0, n1, n2);
		}

		if (strcompare(token, "f")) {
			char* index = obj_read_token(&parser);
			obj_index_t faces[1024*100];
			int numFaces = 0;
			while (index) {
				// print("face index %s \n", index);
				char* indexParts[3];
				strsplit(indexParts, 3, index, "/");
				int vi = atoi(indexParts[0]) - 1;
				int ti = atoi(indexParts[1]) - 1;
				int ni = atoi(indexParts[2]) - 1;
				if (vi < 0) vi = vertexIndex + vi;
				if (ti < 0) ti = texcoordIndex + ti;
				if (ni < 0) ni = normalIndex + ni;
				faces[numFaces++] = (obj_index_t){
					.vertexIndex = vi,
					.texcoordIndex = ti,
					.normalIndex = ni,
				};
				index = obj_read_token(&parser);
			}

			for (int fi=0; fi<(numFaces-2); ++fi) {
				currentMesh->indices[currentMesh->numIndices++] = faces[0];
				currentMesh->indices[currentMesh->numIndices++] = faces[fi+1];
				currentMesh->indices[currentMesh->numIndices++] = faces[fi+2];
			}
		}

		obj_next_line(&parser);
	}

	// Convert to Z up
	// TODO: Maybe have a controllable setting for this
	for (int i=0; i<vertexCount; ++i) {
		vertices[i] = vec3(vertices[i].x, -vertices[i].z, vertices[i].y);
	}
	for (int i=0; i<normalCount; ++i) {
		normals[i] = vec3(normals[i].x, -normals[i].z, normals[i].y);
	}

	obj_model_t model = {
		.vertices = vertices,
		.normals = normals,
		.texcoords = texcoords,
		.vertexCount = vertexCount,
		.normalCount = normalCount,
		.texcoordCount = texcoordCount,
		.meshes = meshes,
		.meshCount = meshCount,
	};
	return model;
}


#endif
#endif