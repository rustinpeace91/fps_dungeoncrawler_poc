#include "raylib.h"
#include "raymath.h"
#include <array>

/*
 * as of now this is AI slop. I do not plan on using most of this code, just to get past blank page syndrome
 * The TODO are real human me tho 
*/


// TODO: remove GBA references. We'll be porting this to the GBA later
constexpr int MAP_SIZE = 8;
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

const std::array <int, 3> wall_tile_radius = {1, 2, 4};

constexpr MinimapConfig MINIMAP;

// TODO: make a class
struct Dungeon {
    // TODO: keep this for now. will be good for testing collision
    std::array<std::array<int, MAP_SIZE>, MAP_SIZE> map = {{
        {1, 1, 1, 1, 1, 1, 1, 1},
        {1, 0, 0, 0, 1, 0, 0, 1},
        {1, 0, 1, 0, 1, 0, 1, 1},
        {1, 0, 1, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 1, 1, 0, 1},
        {1, 1, 1, 0, 1, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 1},
        {1, 1, 1, 1, 1, 1, 1, 1}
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
      float x_axis = 0.0f;
      float width = VIEW_W / (depth * 2);
      int radius = wall_tile_radius[depth - 1];
      // do center wall first

      if(!is_valid_tile(depth, 0)){
          DrawTextureEx(frontwall, Vector2{x_axis, 0.0f}, 0.0f, (float)SCALE, WHITE);
          TraceLog(LOG_WARNING, "=== CENTER WALL DRAWN AT DEPTH %d ===", depth);
      }

      if(depth == 3){
        // bug, remove when you update tiles to be proportional to eachother
        width = 30 * SCALE;
      }
      for(int i=1; i<=radius; i++){
        x_axis = x_axis + width;
        if(!is_valid_tile(depth, i)){
            DrawTextureEx(frontwall, Vector2{x_axis, 0.0f}, 0.0f, (float)SCALE, WHITE);
            TraceLog(LOG_WARNING, "=== RIGHT WALL DRAWN AT DEPTH %d ===", depth);
        }
        if(!is_valid_tile(depth, -i)){
            DrawTextureEx(frontwall, Vector2{-x_axis, 0.0f}, 0.0f, (float)SCALE, WHITE);
            TraceLog(LOG_WARNING, "=== LEFT WALL DRAWN AT DEPTH %d ===", depth);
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
        }
        if (IsKeyPressed(KEY_DOWN) && is_valid_tile(-1, 0)) {
            px -= dx[dir];
            py -= dy[dir];
        }
    }
};

// call this something else
// Helper: Scales any base GBA coordinate/size by SCALE
constexpr int S(int val) {
    return val * SCALE;
}


// Helper: Draws a texture using base 240x160 GBA coordinates (automatically scaled)
void draw_gba_tex(Texture2D tex, int gba_x, int gba_y, bool flip_x = false) {
    float w = static_cast<float>(tex.width);
    float h = static_cast<float>(tex.height);
    Rectangle src = Rectangle{0.0f, 0.0f, flip_x ? -w : w, h};
    DrawTextureRec(tex, src, Vector2{static_cast<float>(S(gba_x)), static_cast<float>(S(gba_y))}, WHITE);
}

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
// Creates a solid shaded wall slice scaled to the target resolution
Texture2D make_wall_tex(int gba_w, int gba_h, int gba_inner_h, Color base, bool is_side_wall) {
    int w = S(gba_w);
    int h = S(gba_h);
    int inner_h = S(gba_inner_h);

    Image img = GenImageColor(w, h, BLANK);
    Color edge_col = Color{20, 20, 25, 255};
    int border = SCALE; // Keep border thickness proportional to resolution

    for (int x = 0; x < w; x++) {
        float u = (w > 1) ? static_cast<float>(x) / static_cast<float>(w - 1) : 0.0f;
        float col_h = is_side_wall ? (h + (inner_h - h) * u) : static_cast<float>(h);
        int top_y = static_cast<int>((h - col_h) * 0.5f + 0.5f);
        int bot_y = h - top_y;

        for (int y = top_y; y < bot_y; y++) {
            bool is_border = (x < border || x >= w - border || y < top_y + border || y >= bot_y - border);
            ImageDrawPixel(&img, x, y, is_border ? edge_col : base);
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

int main() {
    TraceLog(LOG_WARNING, "=== NEW BUILD COMPILED AT %s ===", __TIME__);
    InitWindow(VIEW_W, VIEW_H, "Resolution-Independent Dungeon Prototype");
    SetTargetFPS(60);

    Dungeon dungeon;

    // --- Modular Wall Slices (Automatically generated at SCALE resolution!) ---
    // Depth 1 (x = 0..48, height 160 -> 96)
    Texture2D front_1     = make_wall_tex(240, 160, 160, Color{160, 164, 178, 255}, false);
    Texture2D side_1_left = make_wall_tex(48,  160, 96,  Color{135, 139, 152, 255}, true);

    // Depth 2 (x = 48..78, height 96 -> 56; center box x = 48..192, y = 32..128)
    Texture2D front_2      = make_wall_tex(144, 96, 96, Color{115, 118, 130, 255}, false);
    Texture2D side_front_2 = make_wall_tex(48,  96, 96, Color{102, 105, 116, 255}, false);
    Texture2D side_2_left  = make_wall_tex(30,  96, 56, Color{92, 95, 106, 255},   true);

    // Depth 3 (x = 78..96, height 56 -> 32; center box x = 78..162, y = 52..108)
    Texture2D front_3      = make_wall_tex(84,  56, 56, Color{80, 82, 92, 255},   false);
    Texture2D side_front_3 = make_wall_tex(30,  56, 56, Color{72, 74, 84, 255},   false);
    Texture2D side_3_left  = make_wall_tex(18,  56, 32, Color{65, 67, 77, 255},   true);
    Texture2D background = LoadTexture("resources/f6.png");
    Texture2D frontwall1 = LoadTexture("resources/CW1.png");
    Texture2D frontwall2 = LoadTexture("resources/CW2.png");
    Texture2D frontwall3 = LoadTexture("resources/CW3.png");
    Texture2D sidewall1 = LoadTexture("resources/W1.png");
    Texture2D sidewall2 = LoadTexture("resources/W2.png");
    Texture2D sidewall3 = LoadTexture("resources/W3.png");
    while (!WindowShouldClose()) {
        dungeon.update_input();

        BeginDrawing();
        ClearBackground(BLACK);

        
        // ------------------replace this with actual texture rendering -----------------//
        // 1. Ceiling & Floor
        DrawRectangle(0, 0,         VIEW_W, VIEW_H / 2, Color{42, 40, 50, 255});
        DrawRectangle(0, VIEW_H / 2, VIEW_W, VIEW_H / 2, Color{68, 60, 54, 255});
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
        // 2. DEPTH 3 (Farthest visible layer)
        //

        // front wall 
        // TODO: figure out how to do subsequent side walls, probably make a method for it 
        // if (!dungeon.is_valid_tile(3, 0)) {
        //     DrawTextureEx(frontwall3, Vector2{0.0f, 0.0f}, 0.0f, (float)SCALE, WHITE);
        // }
        dungeon.draw_center_walls_by_depth(frontwall3, 3);
        if (!dungeon.is_valid_tile(2, -1)) {
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall3.width, (float)sidewall3.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall3.width), (float)S(sidewall3.height) };
            Vector2 origin = { 0.0f, 0.0f };
            DrawTexturePro(sidewall3, source, dest, origin, 0.0f, WHITE);

        }
        if (!dungeon.is_valid_tile(2, 1)) {
            DrawTextureEx(sidewall3, Vector2{0.0f, 0.0f}, 0.0f, (float)SCALE, WHITE);
        }


        // 3. DEPTH 2 (Middle layer)
        // front wall 
        // if (!dungeon.is_valid_tile(2, 0)) {
        //     DrawTextureEx(frontwall2, Vector2{0.0f, 0.0f}, 0.0f, (float)SCALE, WHITE);
        // }

        dungeon.draw_center_walls_by_depth(frontwall2, 2);
        // farther left side wall
        if (!dungeon.is_valid_tile(1, -1)) {
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall2.width, (float)sidewall2.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall2.width), (float)S(sidewall2.height) };
            Vector2 origin = { 0.0f, 0.0f };
            DrawTexturePro(sidewall2, source, dest, origin, 0.0f, WHITE);
        }

        if (!dungeon.is_valid_tile(1, 1)) {
            DrawTextureEx(sidewall2, Vector2{0.0f, 0.0f}, 0.0f, (float)SCALE, WHITE);
        }

        // close front wall 
        //

        // TODO: figure out how to do subsequent side walls, probably make a method for it 
        // if (!dungeon.is_valid_tile(1, 0)) {
        //     DrawTextureEx(frontwall1, Vector2{0.0f, 0.0f}, 0.0f, (float)SCALE, WHITE);
        // }
        dungeon.draw_center_walls_by_depth(frontwall1, 1);

        // close left side wall 
  
        if (!dungeon.is_valid_tile(0, -1)) {
            // draw_gba_tex(side_1_left, 0, 0);
            Rectangle source = { 0.0f, 0.0f, -(float)sidewall1.width, (float)sidewall1.height };
            Rectangle dest = { 0.0f, 0.0f, (float)S(sidewall1.width), (float)S(sidewall1.height) };
            Vector2 origin = { 0.0f, 0.0f };
            DrawTexturePro(sidewall1, source, dest, origin, 0.0f, WHITE);


        }
        // close right side wall 
        if (!dungeon.is_valid_tile(0, 1)) {
            // draw_gba_tex(side_1_left, 192, 0, true);
            DrawTextureEx(sidewall1, Vector2{0.0f, 0.0f}, 0.0f, (float)SCALE, WHITE);
        }
        // ----- END AI slop 

        // Mini-map overlay
        // TODO: Make an arrow here, call DrawTriangle after If statement 
        // DrawTriangle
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


        EndDrawing();
    }

    UnloadTexture(front_3);
    UnloadTexture(side_front_3);
    UnloadTexture(side_3_left);
    UnloadTexture(front_2);
    UnloadTexture(side_front_2);
    UnloadTexture(side_2_left);
    UnloadTexture(front_1);
    UnloadTexture(side_1_left);
    UnloadTexture(background);
    UnloadTexture(sidewall1);
    UnloadTexture(sidewall2);
    UnloadTexture(sidewall3);

    UnloadTexture(frontwall1);
    UnloadTexture(frontwall2);
    UnloadTexture(frontwall3);
    CloseWindow();
    return 0;
}
