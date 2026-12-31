#include <vector>
#include <cmath>
#include "raylib.h"

struct Rock
{
    Vector3 position;
    Vector3 scale;

    float roughness;
    float rotation;
    int materialID;
};

struct Cloud
{
    Vector3 position;

    float width;
    float depth;
    float speed;
    float opacity;
};

float Coastline(float x)
{
    return
        5.0f * sinf(0.15f * x)
        + 2.0f * sinf(0.43f * x);
}

float TerrainHeight(float x, float z)
{
    float coast = Coastline(x);

    float distance = z - coast;

    // Large rocky formations
    float large =
        1.2f * sinf(0.12f * x)
             * cosf(0.09f * z);

    // Medium geological variation
    float medium =
        0.35f * sinf(0.7f * x + 0.4f * z);

    // Fine surface roughness
    float small =
        0.04f * sinf(3.0f * x)
              * cosf(2.0f * z);

    // Gradual elevation from ocean to land
    float coastalSlope = 0.12f * distance;

    // Rocky shelf formation
    float shelfHeight = 0.6f;

    float shelf =
        shelfHeight * floorf(
        (large + medium) / shelfHeight
    );

    return coastalSlope
         + shelf
         + small;
}

Mesh CreateTerrainMesh(int width, int depth, float spacing)
{
    std::vector<Vector3> grid;

    // Generate terrain points
    for (int z = 0; z < depth; z++)
    {
        for (int x = 0; x < width; x++)
        {
            float worldX = (x - width / 2.0f) * spacing;
            float worldZ = (z - depth / 2.0f) * spacing;

            grid.push_back({
                worldX,
                TerrainHeight(worldX, worldZ),
                worldZ
            });
        }
    }

    std::vector<Vector3> triangles;

    // Connect neighboring points
    for (int z = 0; z < depth - 1; z++)
    {
        for (int x = 0; x < width - 1; x++)
        {
            int a = z * width + x;
            int b = a + 1;
            int c = (z + 1) * width + x;
            int d = c + 1;

            // Counterclockwise winding when viewed from above
            triangles.push_back(grid[a]);
            triangles.push_back(grid[c]);
            triangles.push_back(grid[b]);

            triangles.push_back(grid[b]);
            triangles.push_back(grid[c]);
            triangles.push_back(grid[d]);
        }
    }

    Mesh mesh = {};

    mesh.vertexCount = static_cast<int>(triangles.size());
    mesh.triangleCount = mesh.vertexCount / 3;

    mesh.vertices = static_cast<float*>(
        MemAlloc(mesh.vertexCount * 3 * sizeof(float))
    );

    mesh.normals = static_cast<float*>(
        MemAlloc(mesh.vertexCount * 3 * sizeof(float))
    );

    mesh.colors = static_cast<unsigned char*>(
       MemAlloc(mesh.vertexCount * 4 * sizeof(unsigned char))
    );

    // Copy positions and calculate face normals
    for (int i = 0; i < mesh.vertexCount; i += 3)
    {
        Vector3 a = triangles[i];
        Vector3 b = triangles[i + 1];
        Vector3 c = triangles[i + 2];

        Vector3 u = {
            b.x - a.x,
            b.y - a.y,
            b.z - a.z
        };

        Vector3 v = {
            c.x - a.x,
            c.y - a.y,
            c.z - a.z
        };

        Vector3 normal = {
            u.y*v.z - u.z*v.y,
            u.z*v.x - u.x*v.z,
            u.x*v.y - u.y*v.x
        };

        float length = sqrtf(
            normal.x*normal.x +
            normal.y*normal.y +
            normal.z*normal.z
        );

        if (length > 0.00001f)
        {
            normal.x /= length;
            normal.y /= length;
            normal.z /= length;
        }

        for (int j = 0; j < 3; j++)
        {
            Vector3 p = triangles[i + j];

            int index = (i + j) * 3;

            mesh.vertices[index] = p.x;
            mesh.vertices[index + 1] = p.y;
            mesh.vertices[index + 2] = p.z;

            mesh.normals[index] = normal.x;
            mesh.normals[index + 1] = normal.y;
            mesh.normals[index + 2] = normal.z;
            
            float height = p.y;
       
            Color terrainColor;

            if (height < 0.0f)
            {
               terrainColor = {95, 85, 75, 255};
            }
            else if (height < 1.0f)
            {
                terrainColor = {145, 110, 85, 255};
            }
            else if (height < 2.5f)
            {
                terrainColor = {120, 90, 70, 255};
            }
            else
            {
                terrainColor = {85, 75, 70, 255};
            }

            int colorIndex = (i + j) * 4;

            mesh.colors[colorIndex] = terrainColor.r;
            mesh.colors[colorIndex + 1] = terrainColor.g;
            mesh.colors[colorIndex + 2] = terrainColor.b;
            mesh.colors[colorIndex + 3] = terrainColor.a;
        }
    }

    UploadMesh(&mesh, false);

    return mesh;
}

void DrawCloud(const Cloud& cloud)
{
    Color cloudColor = {
        245,
        248,
        250,
        (unsigned char)(cloud.opacity * 255)
    };

    DrawCube(
        cloud.position,
        cloud.width,
        0.15f,
        cloud.depth,
        cloudColor
    );
}

int main()
{
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Time Traveler");

    SetTargetFPS(60);

    Camera3D camera = {};

    camera.position = {-12.0f, 3.2f, 10.0f};

    camera.target = {
        -2.0f,
        1.0f,
        -18.0f
    };

    camera.up = {0.0f, 1.0f, 0.0f};

    camera.fovy = 70.0f;
    
    camera.projection = CAMERA_PERSPECTIVE;

    const int width = 1000;
    const int depth = 1000;
    const float spacing = 1.5f;
    
    Mesh terrainMesh = CreateTerrainMesh(1000, 1000, spacing);

    Model terrainModel = LoadModelFromMesh(terrainMesh);

    Vector3 machinePosition = {-5.0f, 1.5f, -3.0f};

    std::vector<Cloud> clouds;
 
    for (int i = 0; i < 40; i++)
    {
       Cloud cloud;

       cloud.position = {
        (float)GetRandomValue(-100, 100),
        (float)GetRandomValue(35, 55),
        (float)GetRandomValue(-100, 100)
       };

       cloud.width = (float)GetRandomValue(10, 30);
       cloud.depth = (float)GetRandomValue(5, 15);

       cloud.speed = (float)GetRandomValue(1, 5) * 0.1f;

       cloud.opacity = 0.3f;

       clouds.push_back(cloud);
    }
  
    Color rockBrown = {125, 91, 67, 255};
    Color darkRock = {82, 70, 62, 255};
    Color sandstone = {164, 128, 95, 255};
    Color oceanBlue = {48, 112, 137, 255};
    Color skyBlue = {165, 202, 225, 255};
        
    while (!WindowShouldClose())
    {
        // Zoom using the mouse wheel.
        float wheel = GetMouseWheelMove();

        camera.position.x -= wheel;
        camera.position.y =
            TerrainHeight(
            camera.position.x,
            camera.position.z
        ) + 1.7f;
        camera.position.z -= wheel;

        float distanceFromCoast =
           machinePosition.z - Coastline(machinePosition.x);
 
        const float seaLevel = 0.0f;

        BeginDrawing();

        ClearBackground(skyBlue);

        float deltaTime = GetFrameTime();

        for (Cloud& cloud : clouds)
        {
           cloud.position.x += cloud.speed * deltaTime;

           if (cloud.position.x > 120.0f)
           {
              cloud.position.x = -120.0f;
           }
        }

        BeginMode3D(camera);

        // Rocky coastal ground
        DrawModel(
           terrainModel,
           {0.0f, 0.0f, 0.0f},
           1.0f,
           WHITE
        );

        // Ocean
        DrawPlane(
            {0.0f, seaLevel, 0.0f},
            {120.0f, 120.0f},
            oceanBlue
        );

        // Time machine
        DrawCylinder(
            machinePosition,
            1.5f,
            1.5f,
            3.0f,
            16,
            DARKGRAY
        );

        DrawCylinderWires(
            machinePosition,
            1.5f,
            1.5f,
            3.0f,
            16,
            LIGHTGRAY
        );

        BeginBlendMode(BLEND_ALPHA);

        for (const Cloud& cloud : clouds)
        {
           DrawCloud(cloud);
        }

        EndBlendMode();

        EndMode3D();

        DrawFPS(1150, 20);

        EndDrawing();
    }
    UnloadModel(terrainModel);
    CloseWindow();

    return 0;
}