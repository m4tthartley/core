/*
	Created by Matt Hartley on 20/12/2026.
	Copyright 2026 GiantJelly. All rights reserved.
*/

#ifndef __CORE_OBJ_HEADER__
#define __CORE_OBJ_HEADER__


#include "core.h"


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
	int vertexIndex;
	int normalIndex;
	int texcoordIndex;
} obj_index_t;

typedef struct {
	char* name;
	vec3_t* vertices;
	vec3_t* normals;
	vec2_t* texcoords;
	obj_index_t* indices;

	int numVertices;
	int numNormals;
	int numTexcoords;
	int numIndices;
} obj_mesh_t;

typedef struct {
	obj_mesh_t* meshes;
	int numMeshes;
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
		++p->cursor;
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

obj_model_t load_obj(void* data, size_t size)
{
	// obj_mesh_t* meshes;
	// int numMeshes = 0;
	obj_model_t model = {0};
	obj_mesh_t* currentMesh = NULL;

	obj_parser_t parser = {
		.data = data,
		.cursor = data,
		.dataSize = size
	};

	print("Loading obj... \n");

	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		// print("token: %s \n", token);

		if (strcompare(token, "o")) {
			++model.numMeshes;
		}
	}

	model.meshes = OBJ_ALLOC(sizeof(obj_mesh_t) * model.numMeshes);
	model.numMeshes = 0;
	currentMesh = NULL;

	parser = (obj_parser_t){
		.data = data,
		.cursor = data,
		.dataSize = size
	};

	// Precomputer how many elements in each array
	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		// print("token: %s \n", token);

		if (strcompare(token, "o")) {
			char* name = obj_read_token(&parser);
			currentMesh = model.meshes + model.numMeshes;
			++model.numMeshes;
			currentMesh->name = name;
		}

		if (strcompare(token, "v")) {
			++currentMesh->numVertices;
		}

		if (strcompare(token, "vt")) {
			++currentMesh->numTexcoords;
		}

		if (strcompare(token, "vn")) {
			++currentMesh->numNormals;
		}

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

	for (int i=0; i<model.numMeshes; ++i) {
		model.meshes[i].vertices = OBJ_ALLOC(sizeof(vec3_t)*model.meshes[i].numVertices);
		model.meshes[i].normals = OBJ_ALLOC(sizeof(vec3_t)*model.meshes[i].numNormals);
		model.meshes[i].texcoords = OBJ_ALLOC(sizeof(vec2_t)*model.meshes[i].numTexcoords);
		model.meshes[i].indices = OBJ_ALLOC(sizeof(obj_index_t)*model.meshes[i].numIndices);

		model.meshes[i].numVertices = 0;
		model.meshes[i].numNormals = 0;
		model.meshes[i].numTexcoords = 0;
		model.meshes[i].numIndices = 0;
	}

	// Parse again to store data
	parser = (obj_parser_t){
		.data = data,
		.cursor = data,
		.dataSize = size
	};

	model.numMeshes = 0;
	currentMesh = NULL;

	obj_index_t preDataOffset = {0};

	while (!parser.eof) {
		char* token = obj_read_token(&parser);
		// print("token: %s \n", token);

		if (strcompare(token, "o")) {
			// Start of object definition
			char* name = obj_read_token(&parser);

			// print("object %s \n", name);

			if (currentMesh) {
				preDataOffset.vertexIndex += currentMesh->numVertices;
				preDataOffset.normalIndex += currentMesh->numNormals;
				preDataOffset.texcoordIndex += currentMesh->numTexcoords;
			}

			currentMesh = model.meshes + model.numMeshes;
			++model.numMeshes;
			// print("%s \n", currentMesh->name);
		}

		if (strcompare(token, "v")) {
			// Start of vertex position
			float f0 = atof(obj_read_token(&parser));
			float f1 = atof(obj_read_token(&parser));
			float f2 = atof(obj_read_token(&parser));

			// print("vertex %f, %f, %f \n", f0, f1, f2);
			currentMesh->vertices[currentMesh->numVertices++] = vec3(f0, f2, f1);
		}

		if (strcompare(token, "vt")) {
			// Start of vertex texcoord
			float t0 = atof(obj_read_token(&parser));
			float t1 = atof(obj_read_token(&parser));

			// print("texcoord %f, %f \n", t0, t1);
			currentMesh->texcoords[currentMesh->numTexcoords++] = vec2(t0, t1);
		}

		if (strcompare(token, "vn")) {
			// Start of vertex normal
			float n0 = atof(obj_read_token(&parser));
			float n1 = atof(obj_read_token(&parser));
			float n2 = atof(obj_read_token(&parser));

			// print("normal %f, %f, %f \n", n0, n1, n2);
			currentMesh->normals[currentMesh->numNormals++] = vec3(n0, n1, n2);
		}

		if (strcompare(token, "f")) {
			char* index = obj_read_token(&parser);
			obj_index_t faces[1024];
			int numFaces = 0;
			while (index) {
				// print("face index %s \n", index);
				char* indexParts[3];
				strsplit(indexParts, 3, index, "/");
				faces[numFaces++] = (obj_index_t){
					.vertexIndex = atoi(indexParts[0]) - 1 - preDataOffset.vertexIndex,
					.texcoordIndex = atoi(indexParts[1]) - 1 - preDataOffset.normalIndex,
					.normalIndex = atoi(indexParts[2]) - 1 - preDataOffset.texcoordIndex,
				};
				index = obj_read_token(&parser);
			}
			++numFaces;

			for (int fi=0; fi<(numFaces-2); ++fi) {
				currentMesh->indices[currentMesh->numIndices++] = faces[0];
				currentMesh->indices[currentMesh->numIndices++] = faces[fi+1];
				currentMesh->indices[currentMesh->numIndices++] = faces[fi+2];
			}
		}
	}

	return model;
}


#endif
#endif