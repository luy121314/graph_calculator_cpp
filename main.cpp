#include "raylib.h"

#include<bits/stdc++.h>

// tamanho das células padronizadas;
const int tamanho_da_celula = 25;

int main(){

    InitWindow(800, 600, "grid");
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    
    ToggleFullscreen();
    
    SetTargetFPS(60);

    int larg = GetScreenWidth();
    int alt = GetScreenHeight();

    const int move_x = larg;
    const int move_y = alt;
    //eixo X e Y da matriz;
    int eixo_x;
    
    int eixo_y;
    //definições de câmera;

    Camera2D cam = { 0 };
    
    cam.target = {0, 0};

    cam.offset = {GetScreenWidth()/2.0f, GetScreenHeight()/2.0f};

    cam.zoom = 1.0f;
    
    eixo_x = floor(cam.target.x/tamanho_da_celula) - 1;
    eixo_y = floor(cam.target.y/tamanho_da_celula) - 1;

    while (!WindowShouldClose()){

        //VELOCIDADE base;
        float speed = 10.0f;
        
        //movmento da câmera;
        if (IsKeyDown(KEY_W)){
            cam.target.y -= speed;
        }

        if (IsKeyDown(KEY_S)){
            cam.target.y += speed;
        }

        if (IsKeyDown(KEY_A)){
            cam.target.x -= speed;
        }

        if (IsKeyDown(KEY_D)){
            cam.target.x += speed;
        }
        //tamanho atual da janela;
        
        alt = GetScreenHeight();

        larg = GetScreenWidth();

        int prim_col = floor((cam.target.x - larg/2.0f)/tamanho_da_celula) - 1;
        int ult_col = ceil((cam.target.x + larg/2.0f)/tamanho_da_celula) + 1;
        int prim_linha = floor((cam.target.y - alt/2.0f)/tamanho_da_celula) - 1;
        int ult_linha = ceil((cam.target.y + alt/2.0f)/tamanho_da_celula) + 1;



        BeginDrawing();


        ClearBackground(RAYWHITE);

        BeginMode2D(cam);


        for(int i = prim_linha; i<=ult_linha;i++){
            DrawLine(prim_col*tamanho_da_celula, i*tamanho_da_celula, ult_col * tamanho_da_celula, i*tamanho_da_celula, GRAY);
        }

        for(int i =  prim_col; i<=ult_col;i++){
            DrawLine(i*tamanho_da_celula, prim_linha*tamanho_da_celula, i*tamanho_da_celula, ult_linha*tamanho_da_celula, GRAY);
        }

        DrawLine(eixo_x,cam.target.y - GetScreenHeight(), eixo_x,cam.target.y + GetScreenHeight(), BLUE);
        DrawLine(cam.target.x - GetScreenWidth(), eixo_y, cam.target.x + GetScreenWidth(), eixo_y, BLUE);

        
        EndMode2D();
        
        EndDrawing();
    }

    CloseWindow();

    return 0;
}