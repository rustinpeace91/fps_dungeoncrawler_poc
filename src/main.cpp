#include "raylib.h"
#include "raymath.h"
#include <array>



// TODO: remove GBA references. We'll be porting this to the GBA later
constexpr int MAP_SIZE = 16;
constexpr int GBA_W = 240;
constexpr int GBA_H = 160;

// Change SCALE to render at true higher resolutions while keeping exact GBA proportions:
// 1 = 240x160 (Native GBA)
// 2 = 480x320 (2x)
// 3 = 720x480 (3x)
// 4 = 960x640 (4x)
constexpr int SCALE = 4;

constexpr int VIEW_W = GBA_W * SCALE;
constexpr int VIEW_H = GBA_H * SCALE;

struct MinimapConfig {
    float screen_offset = 4.0f;
    float tile_stride = 4.0f;
    float square_size = 3.0f;
    float arrow_radius = 1.5f;
};

enum class SideWalls {
  SIDE_WALL_1,
  SIDE_WALL_2,
  SIDE_WALL_3,
  SIDE_WALL_4,
  FAR_SIDE_WALL_1,
  FAR_SIDE_WALL_2,
  FAR_SIDE_WALL_3
};

// call this something else
// Helper: Scales any base GBA coordinate/size by SCALE
constexpr int S(int val) {
    return val * SCALE;
}

constexpr Vector2 scale_vector(Vector2 input_vector){
  return Vector2{
    (float)S(input_vector.x),
    (float)S(input_vector.y)
  };
};

constexpr std::array <Vector2, 3> side_wall_coords = {{
  Vector2{0, 0},
  Vector2{0, 0},
  Vector2{0, 0},
}};

constexpr Vector2 return_side_wall_coords(SideWalls side_walls){
  switch(side_walls){
    case SideWalls::SIDE_WALL_1: return scale_vector(Vector2{0, 0});
    case SideWalls::SIDE_WALL_2: return scale_vector(Vector2{0, 0});
    case SideWalls::SIDE_WALL_3: return scale_vector(Vector2{0, 0});
    case SideWalls::SIDE_WALL_4: return scale_vector(Vector2{0, 0});
    case SideWalls::FAR_SIDE_WALL_1: return scale_vector(Vector2{0, 0});
    case SideWalls::FAR_SIDE_WALL_2: return scale_vector(Vector2{0, 0});
    case SideWalls::FAR_SIDE_WALL_3: return scale_vector(Vector2{0, 0});
  }
}

struct WallTileConfig {
  // X and Y coordinates are of the center tile
  float x;
  float y;
  float width;
  float scale;
  int radius;
};

constexpr std::array <WallTileConfig, 4> wall_tile_configs = {{
  {0, 0, 178, 1, 1},
  {0, 0, 76, 1, 2},
  {0, 0, 48, 1, 3},
  {0, 0, 36, 1, 5}
}};

constexpr MinimapConfig MINIMAP;


// TODO: make a class
struct Dungeon {
    // TODO: keep this for now. will be good for testing collision

std::array<std::array<int, MAP_SIZE>, MAP_SIZE> map = {{
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 1, 1, 0, 1},
    {1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1},
    {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1},
    {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1},
    {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1},
    {1, 0, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}
}};

    // Directions: 0=North, 1=East, 2=South, 3=West
    // TODO: make this more clear and easy to read
    static constexpr std::array<int, 4> dx = {0, 1, 0, -1};
    static constexpr std::array<int, 4> dy = {-1, 0, 1, 0};
    static constexpr std::array<int, 4> angles = {0, 90, 180, 270};

    // TODO: sure why not
    int px = 1;
    int py = 6;
    int dir = 0;

    bool floor_flip=false;
    bool show_minimap=false;
    
    // TODO: Either specify the exact coordinates in params or rename it to 'is_open_space'
    // TODO: specify that this is valid tile, bool or int return?
    bool is_valid_tile(int forward, int side) const {
        int right_dir = (dir + 1) % 4;
        int tx = px + dx[dir] * forward + dx[right_dir] * side;
        int ty = py + dy[dir] * forward + dy[right_dir] * side;

        if (tx < 0 || tx >= MAP_SIZE || ty < 0 || ty >= MAP_SIZE) {
            return false;
        }
        return map[ty][tx] == 0;
    }

    void draw_center_walls_by_depth(Texture2D frontwall, int depth){
      WallTileConfig config = wall_tile_configs[depth - 1];
      float center_tile_x_axis = config.x * SCALE;
      float y_axis = config.y * SCALE;
      float width = config.width * SCALE;
      int radius = config.radius;
      // do center wall first

      if(!is_valid_tile(depth, 0)){
          DrawTextureEx(frontwall, Vector2{center_tile_x_axis, config.y}, 0.0f, (float)SCALE, WHITE);
      }

      // if(depth == 3){
      //   // bug, remove when you update tiles to be proportional to eachother
      //   width = 30 * SCALE;
      // }
      for(int i=1; i<=radius; i++){
        center_tile_x_axis = center_tile_x_axis + width;
        if(!is_valid_tile(depth, i)){
            DrawTextureEx(frontwall, Vector2{center_tile_x_axis, y_axis}, 0.0f, (float)SCALE, WHITE);
        }
        if(!is_valid_tile(depth, -i)){
            DrawTextureEx(frontwall, Vector2{-center_tile_x_axis, y_axis}, 0.0f, (float)SCALE, WHITE);
        }
      }
    }



    // TODO: keep this. pretty straightforward, left and right turns player, up and down changes position if a tile exists. maybe clean up the formulas and make them more readable
    void update_input() {
        if (IsKeyPressed(KEY_LEFT))  dir = (dir + 3) % 4;
        if (IsKeyPressed(KEY_RIGHT)) dir = (dir + 1) % 4;

        if (IsKeyPressed(KEY_UP) && is_valid_tile(1, 0)) {
            px += dx[dir];
            py += dy[dir];
            floor_flip = !floor_flip;
        }
        if (IsKeyPressed(KEY_DOWN) && is_valid_tile(-1, 0)) {
            px -= dx[dir];
            py -= dy[dir];
            floor_flip = !floor_flip;
        }
        if (IsKeyPressed(KEY_M)){
          show_minimap = !show_minimap;
        }
    }
};




void draw_minimap_arrow(int px, int py, int dir) {
    // TODO: move angles outta here and make this a dungeon method
    static constexpr std::array<float, 4> angles = {270.0, 0.0, 90.0, 180.0};
    float angle_deg = angles[dir];
    Vector2 center = {
        (MINIMAP.screen_offset + (px * MINIMAP.tile_stride) + MINIMAP.arrow_radius) * SCALE,
        (MINIMAP.screen_offset + (py * MINIMAP.tile_stride) + MINIMAP.arrow_radius) * SCALE
    };
    float half_size = ( MINIMAP.tile_stride * 0.4f) * SCALE;
    DrawPoly(center, 3, half_size, angle_deg, RED);
}

int main() {
    TraceLog(LOG_WARNING, "=== NEW BUILD COMPILED AT %s ===", __TIME__);
    InitWindow(VIEW_W, VIEW_H, "Resolution-Independent Dungeon Prototype");
    SetTargetFPS(60);

    Dungeon dungeon;

    Texture2D background = LoadTexture("resources/f6.png");
    Texture2D frontwall1 = LoadTexture("resources/CW1.png");
    Texture2D frontwall2 = LoadTexture("resources/CW2.png");
    Texture2D frontwall3 = LoadTexture("resources/CW3.png");
    Texture2D frontwall4 = LoadTexture("resources/CW4.png");
    Texture2D sidewall1 = LoadTexture("resources/W1.png");
    Texture2D sidewall2 = LoadTexture("resources/W2.png");
    Texture2D sidewall3 = LoadTexture("resources/W3.png");
    Texture2D sidewall4 = LoadTexture("resources/W4.png");

    Texture2D farsidewall1 = LoadTexture("resources/FW1.png");
    Texture2D farsidewall2 = LoadTexture("resources/FW2.png");
    Texture2D farsidewall3 = LoadTexture("resources/FW3.png");
    Texture2D floorceiling = LoadTexture("resources/floorceiling.png");
    while (!WindowShouldClose()) {
        dungeon.update_input();

        BeginDrawing();
        ClearBackground(BLACK);

        
        // ------------------replace this with actual texture rendering -----------------//
        // 1. Ceiling & Floor

        Rectangle floor_source = { 0.0f, 0.0f, (float)floorceiling.width, (float)floorceiling.height };
        if(dungeon.floor_flip){
          floor_source = { 0.0f, 0.0f, -(float)floorceiling.width, (float)floorceiling.height };
        }
        Rectangle floor_dest = { 0.0f, 0.0f, (float)S(floorceiling.width), (float)S(floorceiling.height) };
        Vector2 floor_origin = return_side_wall_coords(SideWalls::SIDE_WALL_3);
        DrawTexturePro(floorceiling, floor_source, floor_dest, floor_origin, 0.0f, WHITE);
        // HORIZON
        DrawTexturePro(
            background,
            Rectangle{0, 0, (float)background.width, (float)background.height},
            Rectangle{
                (float)(VIEW_W - background.width * 4) / 4,
                (float)(VIEW_H - background.height * 4) / 4,
                (float)(background.width * 4),
                (float)(background.height * 4)
            },
            Vector2{0, 0},
            0.0f,
            WHITE
        );
        // TODO: right now we are just checking for invalid tiles, but eventually we will have to check for all types
        //
        // TODO: too much repetition here. make a function/method for rendering a set of side wall tiles 
  
        // DEPTH 4 (farthest)
      
        // front wall 
        dungeon.draw_center_walls_by_depth(frontwall4, 4);

        // FAR WALL TILES


        // left tile
        if (!dungeon.is_valid_tile(3, -2)) {
            Rectangle source = { 0.0f, 0.0f, (float)farsidewall3.width, (float)farsidewall3.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(farsidewall3.width), (float)S(farsidewall3.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::FAR_SIDE_WALL_3);
            DrawTexturePro(farsidewall3, source, dest, origin, 0.0f, WHITE);

        }
        //right tile
        if (!dungeon.is_valid_tile(3, 2)) {
            Rectangle source = { 0.0f, 0.0f, -(float)farsidewall3.width, (float)farsidewall3.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(farsidewall3.width), (float)S(farsidewall3.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::FAR_SIDE_WALL_3);
            DrawTexturePro(farsidewall3, source, dest, origin, 0.0f, WHITE);
        }

        // CLOSE WALL TILES
        // left tile
        if (!dungeon.is_valid_tile(3, -1)) {
            Rectangle source = { 0.0f, 0.0f, (float)sidewall4.width, (float)sidewall4.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall4.width), (float)S(sidewall4.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_4);
            DrawTexturePro(sidewall4, source, dest, origin, 0.0f, WHITE);

        }
        //right tile
        if (!dungeon.is_valid_tile(3, 1)) {
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall4.width, (float)sidewall4.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall4.width), (float)S(sidewall4.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_4);
            DrawTexturePro(sidewall4, source, dest, origin, 0.0f, WHITE);
        }



        // DEPTH 3

        // front wall 
        dungeon.draw_center_walls_by_depth(frontwall3, 3);



        // FAR WALL TILES
        // left tile
        if (!dungeon.is_valid_tile(2, -2)) {
            Rectangle source = { 0.0f, 0.0f, (float)farsidewall2.width, (float)farsidewall2.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(farsidewall2.width), (float)S(farsidewall2.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::FAR_SIDE_WALL_2);
            DrawTexturePro(farsidewall2, source, dest, origin, 0.0f, WHITE);

        }
        //right tile
        if (!dungeon.is_valid_tile(2, 2)) {
            Rectangle source = { 0.0f, 0.0f, -(float)farsidewall2.width, (float)farsidewall2.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(farsidewall2.width), (float)S(farsidewall2.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::FAR_SIDE_WALL_2);
            DrawTexturePro(farsidewall2, source, dest, origin, 0.0f, WHITE);
        }

        // CLOSE WALL TILES
        // left tile
        if (!dungeon.is_valid_tile(2, -1)) {
            Rectangle source = { 0.0f, 0.0f, (float)sidewall3.width, (float)sidewall3.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall3.width), (float)S(sidewall3.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_3);
            DrawTexturePro(sidewall3, source, dest, origin, 0.0f, WHITE);

        }
        //right tile
        if (!dungeon.is_valid_tile(2, 1)) {
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall3.width, (float)sidewall3.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall3.width), (float)S(sidewall3.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_3);
            DrawTexturePro(sidewall3, source, dest, origin, 0.0f, WHITE);
        }


        // DEPTH 2
        dungeon.draw_center_walls_by_depth(frontwall2, 2);

        // FAR WALL TILES
        // left tile
        if (!dungeon.is_valid_tile(1, -2)) {
            Rectangle source = { 0.0f, 0.0f, (float)farsidewall1.width, (float)farsidewall1.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(farsidewall1.width), (float)S(farsidewall1.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::FAR_SIDE_WALL_1);
            DrawTexturePro(farsidewall1, source, dest, origin, 0.0f, WHITE);

        }
        if (!dungeon.is_valid_tile(1, 2)) {
            Rectangle source = { 0.0f, 0.0f, -(float)farsidewall1.width, (float)farsidewall1.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(farsidewall1.width), (float)S(farsidewall1.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::FAR_SIDE_WALL_1);
            DrawTexturePro(farsidewall1, source, dest, origin, 0.0f, WHITE);

        }
        
        // CLOSE TILES
        //left side wall
        if (!dungeon.is_valid_tile(1, -1)) {
            Rectangle source = { 0.0f, 0.0f, (float)sidewall2.width, (float)sidewall2.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall2.width), (float)S(sidewall2.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_2);
            DrawTexturePro(sidewall2, source, dest, origin, 0.0f, WHITE);
        }

        if (!dungeon.is_valid_tile(1, 1)) {
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall2.width, (float)sidewall2.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall2.width), (float)S(sidewall2.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_2);
            DrawTexturePro(sidewall2, source, dest, origin, 0.0f, WHITE);
        }


        // DEPTH 1 (closest)

        dungeon.draw_center_walls_by_depth(frontwall1, 1);

        // close left side wall 
  
        if (!dungeon.is_valid_tile(0, -1)) {
            Rectangle source = { 0.0f, 0.0f, (float)sidewall1.width, (float)sidewall1.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall1.width), (float)S(sidewall1.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_1);
            DrawTexturePro(sidewall1, source, dest, origin, 0.0f, WHITE);


        }
        // close right side wall 
        if (!dungeon.is_valid_tile(0, 1)) {
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall1.width, (float)sidewall1.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall1.width), (float)S(sidewall1.height) };
            Vector2 origin = return_side_wall_coords(SideWalls::SIDE_WALL_1);
            DrawTexturePro(sidewall1, source, dest, origin, 0.0f, WHITE);
        }

        // Mini-map overlay
        // DrawTriangle
        if(dungeon.show_minimap){
          for (int y = 0; y < MAP_SIZE; y++) {
              for (int x = 0; x < MAP_SIZE; x++) {
                  Color c = dungeon.map[y][x] ? WHITE : DARKGRAY;
                  if (x == dungeon.px && y == dungeon.py){
                    c = RED;
                    // DrawTria
                    // DrawRectangle(S(4 + x * 4), S(4 + y * 4), S(3), S(3), c);
                    draw_minimap_arrow(dungeon.px, dungeon.py, dungeon.dir);
                  } else {
                    DrawRectangle(S(4 + x * 4), S(4 + y * 4), S(3), S(3), c);
                  }
              }
          }
        }


        EndDrawing();
    }

    UnloadTexture(background);
    UnloadTexture(sidewall1);
    UnloadTexture(sidewall2);
    UnloadTexture(sidewall3);
    UnloadTexture(sidewall4);

    UnloadTexture(frontwall1);
    UnloadTexture(frontwall2);
    UnloadTexture(frontwall3);
    UnloadTexture(frontwall4);
    UnloadTexture(floorceiling);

    UnloadTexture(farsidewall1);
    UnloadTexture(farsidewall2);
    UnloadTexture(farsidewall3);
    CloseWindow();
    return 0;
}
