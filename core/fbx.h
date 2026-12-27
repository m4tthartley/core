/*
	Created by Matt Hartley on 27/12/2026.
	Copyright 2026 GiantJelly. All rights reserved.
*/

#ifndef CORE_FBX_HEADER
#define CORE_FBX_HEADER

#include "core/core.h"


// typedef struct {
// 	char magic[21];
// 	char reserved[2];
// 	uint32_t version;
// } fbx_header_t __attribute__((__packed__));

typedef struct __attribute__((packed)) {
	uint32_t endOffset;
	uint32_t numProperties;
	uint32_t propertyListLen;
	uint8_t nameLen;
	char name[];
} fbx_node_t;

typedef struct {
	char type;
	char data[];
} fbx_property_t;


#ifdef CORE_IMPL


#ifndef CORE_ALLOC
#	define FBX_ALLOC fbx_alloc_memory
#else
#	define FBX_ALLOC CORE_ALLOC
#endif
#ifndef CORE_FREE
#	define FBX_FREE fbx_free_memory
#else
#	define FBX_FREE CORE_FREE
#endif


void* fbx_alloc_memory(size_t size)
{
	void* p = malloc(size);
	return p;
}

void fbx_free_memory(void* p)
{
	free(p);
}

void* fbx_load_file(char* path, size_t* sizeOut)
{
	file_t fd = sys_open(path);
	if (!fd) {
		return NULL;
	}

	stat_t info = sys_fstat(fd);
	void* data = FBX_ALLOC(info.size);
	sys_read(fd, 0, data, info.size);
	sys_close(fd);

	if (sizeOut) {
		*sizeOut = info.size;
	}
	return data;
}

int fbx_parse_record(fbx_node_t* node)
{
	if (!node->endOffset) {
		print("NULL RECORD \n");
		return sizeof(fbx_node_t);
	}

	print("Record: %s, end %u \n", strsubstr(node->name, 0, node->nameLen), node->endOffset);

	fbx_property_t* prop = (fbx_property_t*)((uint8_t*)node + sizeof(fbx_node_t) + node->nameLen);
	for (int i=0; i<node->numProperties; ++i) {
		print("\tProperty: %c, ", prop->type);

		switch (prop->type) {
			case 'Y':
				print("%i", (int)(*(int16_t*)prop->data));
				break;
			case 'C':
				print("%i", (int)(*(bool_t*)prop->data));
				break;
			case 'I':
				print("%i", (int)(*(int*)prop->data));
				break;
			case 'F':
				print("%f", (float)(*(float*)prop->data));
				break;
			case 'D':
				print("%i", (double)(*(double*)prop->data));
				break;
			case 'L':
				print("%li", (int64_t)(*(int64_t*)prop->data));
				break;
			case 'S': {
				uint32_t* len = (uint32_t*)prop->data;
				char* str = (char*)(len + 1);
				print("len: %u, str: %s", *len, strsubstr(str, 0, *len));
			} break;
			default:
				assert(FALSE);
		}

		print("\n");

		break;
	}

	return sizeof(fbx_node_t) + node->nameLen + node->propertyListLen;
}

void load_fbx(char* filename)
{
	// print("header %i \n", sizeof(fbx_header_t));

	byte_t* data = fbx_load_file(filename, NULL);
	char* fileMagic = data;
	char* reserved = data + 21;
	uint32_t* version = (uint32_t*)(data + 23);

	print("FBX: %s \n", fileMagic);
	print("version: %u \n", *version);

	fbx_node_t* firstNode = (fbx_node_t*)(data + 27);
	int size = fbx_parse_record(firstNode);

	byte_t* ptr = (uint8_t*)firstNode + size;
	while ((ptr-data) < firstNode->endOffset) {
		int size = fbx_parse_record((fbx_node_t*)ptr);

		ptr = (uint8_t*)ptr + size;
	}
	
	// fbx_node_t* next = data + 27 + sizeof(fbx_node_t) + firstNode->nameLen;
	// // print("node %s \n", next->name);
	// int offset = fbx_parse_record(next);

	// next = (fbx_node_t*)((uint8_t*)next + offset);
	// offset = fbx_parse_record(next);

	// next = (fbx_node_t*)((uint8_t*)next + offset);
	// offset = fbx_parse_record(next);

	// next = (fbx_node_t*)((uint8_t*)next + offset);
	// offset = fbx_parse_record(next);

	// next = (fbx_node_t*)((uint8_t*)next + offset);
	
	// while (next->name[0]) {
	// 	offset = fbx_parse_record(next);
	// 	next = (fbx_node_t*)((uint8_t*)next + offset);
	// }

	int x = 0;
}


#endif
#endif
