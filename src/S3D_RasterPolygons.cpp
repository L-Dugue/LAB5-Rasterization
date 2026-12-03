
void S3D_DrawTriangleWireframes(S3D_Renderer* renderer, Vector3 ndc0, Vector3 ndc1, Vector3 ndc2, Color color0, Color color1 = BLANK, Color color2 = BLANK)
{

	Vector2i v0 = S3D_NDCToScreen(renderer, ndc0);
	Vector2i v1 = S3D_NDCToScreen(renderer, ndc1);
	Vector2i v2 = S3D_NDCToScreen(renderer, ndc2);



	S3D_DrawLine(renderer, v0.x, v0.y, v1.x, v1.y, color0);
	S3D_DrawLine(renderer, v1.x, v1.y, v2.x, v2.y, color0);
	S3D_DrawLine(renderer, v2.x, v2.y, v0.x, v0.y, color0);
}

void S3D_DrawMeshWireframes(S3D_Renderer* renderer, const S3D_Mesh& mesh, Matrix mvp, Color color)
{
	for (size_t i = 0; i < mesh.indices.size(); i += 3)
	{
		// Get correct index from 0 to 2
		uint16_t index0 = mesh.indices[i + 0];
		uint16_t index1 = mesh.indices[i + 1];
		uint16_t index2 = mesh.indices[i + 2];

		// Get the NDCs needed to properly render the shape
		Vector3 ndc0 = mesh.positions[index0];
		Vector3 ndc1 = mesh.positions[index1];
		Vector3 ndc2 = mesh.positions[index2];


		ndc0 = MatrixPerspectiveDivide(ndc0, mvp);
		ndc1 = MatrixPerspectiveDivide(ndc1, mvp);
		ndc2 = MatrixPerspectiveDivide(ndc2, mvp);

		S3D_DrawTriangleWireframes(renderer, ndc0, ndc1, ndc2, color);
	}
}

void S3D_DrawMeshWireframesColor(S3D_Renderer* renderer, const S3D_Mesh& mesh, Matrix mvp, const std::vector<Color>& colors)
{
	
}

void S3D_DrawMesh(S3D_Renderer* renderer, const S3D_Mesh& mesh, S3D_UniformData uniform, S3D_FragmentShader shader)
{	
	/// Step 1. Transform all vertices
	std::vector<S3D_Vertex> vertices;
	vertices.resize(mesh.indices.size());
	for (size_t i = 0; i < vertices.size(); i++)
	{
		Vector3 position_local = mesh.positions[mesh.indices[i]];
		Vector3 normal_local = mesh.normals[mesh.indices[i]];
		Vector2 tcoord_local = mesh.tcoords[mesh.indices[i]];

		S3D_Vertex& v = vertices[i];
		v.position = position_local * uniform.world;
		v.normal = normal_local * uniform.normal;
		v.tcoord = tcoord_local;

		v.ndc = MatrixPerspectiveDivide(position_local, uniform.mvp);
		v.screen = S3D_NDCToScreen(renderer, v.ndc);
	}

	// Step 2. Calculating the Axis Aligned Bounding Boxes for Color Filling
	std::vector<S3D_Rectangle> aabbs;
	aabbs.resize(vertices.size() / 3);
	for(size_t i = 0; i < aabbs.size(); i++)
	{
		Vector2i min = { 0, 0 };
		Vector2i max = { renderer->width - 1, renderer->height - 1 };

		// Flipped, as so we can make it likely as possible for box to bound our triangle.
		S3D_Rectangle& aabb = aabbs[i];
		aabb.min = max;
		aabb.max = min;
						
		for (size_t j = 0; j < 3; j++) 
		{
			S3D_Vertex& v = vertices[i * 3 + j];
			aabb.min = Vector2iMin(aabb.min, v.screen);
			aabb.max = Vector2iMax(aabb.max, v.screen);
		}

		aabb.min = Vector2iMax(min, aabb.min);
		aabb.max = Vector2iMin(max, aabb.max);
	}

	// Step 3. Rendering out the Pixels needed
	for(size_t i = 0; i < vertices.size(); i+=3)
	{
		// Barycenter Coordinates... Coordinates within a triangle...
		// Also known as Trilinear Interpolation
		const S3D_Vertex& vert0 = vertices[i + 0];
		const S3D_Vertex& vert1 = vertices[i + 1];
		const S3D_Vertex& vert2 = vertices[i + 2];

		const S3D_Rectangle& aabb = aabbs[i / 3]; // Gets the current box
		for(int x = aabb.min.x; x <= aabb.max.x; x++)
		{
			for (int y = aabb.min.y; y <= aabb.max.y; y++)
			{
				Vector3 p = { x, y, 0.0f };
				Vector3 a = { vert0.screen.x, vert0.screen.y, 0.0f };
				Vector3 b = { vert1.screen.x, vert1.screen.y, 0.0f };
				Vector3 c = { vert2.screen.x, vert2.screen.y, 0.0f };
				Vector3 BarCen = Vector3Barycenter(p, a, b, c);

				bool low = BarCen.x < 0.0f || BarCen.y < 0.0f || BarCen.z < 0.0f;
				bool high = BarCen.x > 1.0f || BarCen.y > 1.0f || BarCen.z > 1.0f;
				if (low || high) continue;

				// LAB 5 - Completed: Adjusting depth_buffer to prevent showing the back of mesh
				
				float buffer_x = vert0.ndc.z * BarCen.x;
				float buffer_y = vert1.ndc.z * BarCen.y;
				float buffer_z = vert2.ndc.z * BarCen.z;

				float depth = buffer_x + buffer_y + buffer_z;
				if(depth > S3D_GetPixelDepth(renderer->depth_buffer, x, y))
				{
					continue;
				}
				else
				{					
					S3D_SetPixelDepth(renderer->depth_buffer, x, y, depth);
				}

				

				Vector3 pos = vert0.position * BarCen.x + vert1.position * BarCen.y + vert2.position * BarCen.z;
				pos = Vector3Clamp(pos, Vector3Zeros, Vector3Ones);

				//Color color_baryCentric = ColorFromNormalized({ BarCen.x, BarCen.y, BarCen.z, 1.f });
				Color color_Position = ColorFromNormalized({ pos.x, pos.y, pos.z, 1.f });
				S3D_SetPixelColor(renderer->color_buffer, x, y, color_Position);
			}
		}
	}
}
