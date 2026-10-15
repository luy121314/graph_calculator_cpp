
#include<bits/stdc++.h>

#include "raylib.h"

// tamanho das células padronizadas;
const int tamanho_da_celula = 25;

const int tamanho_da_fonte = 10;

void camera_move(const float speed, float& cam_x, float& cam_y){

    if (IsKeyDown(KEY_W)){
        cam_y -= speed;
    }

    if (IsKeyDown(KEY_S)){
        cam_y += speed;
    }

    if (IsKeyDown(KEY_A)){
        cam_x -= speed;
    }

    if (IsKeyDown(KEY_D)){
        cam_x += speed;
    }

    if(IsKeyDown(KEY_W) && IsKeyDown(KEY_LEFT_SHIFT)){
        cam_y -= 2*speed;
    }

    if(IsKeyDown(KEY_A) && IsKeyDown(KEY_LEFT_SHIFT)){
        cam_x -= 2*speed;
    }

    if(IsKeyDown(KEY_S) && IsKeyDown(KEY_LEFT_SHIFT)){
        cam_y += 2*speed;
    }
    
    if(IsKeyDown(KEY_D) && IsKeyDown(KEY_LEFT_SHIFT)){
        cam_x += 2*speed;
    }
    

}


void desenho_malha(int prim_linha, int prim_col, int ult_linha, int ult_col, const int eixo_x, const int eixo_y, const int alt, const int larg, float cam__y, float cam__x){

    //desenha as colunas;
    for(int i = prim_linha; i<=ult_linha;i++){
        DrawLine(prim_col*tamanho_da_celula, i*tamanho_da_celula, ult_col * tamanho_da_celula, i*tamanho_da_celula, GRAY);
    }

    //desenha as linhas
    for(int i =  prim_col; i<=ult_col;i++){
        DrawLine(i*tamanho_da_celula, prim_linha*tamanho_da_celula, i*tamanho_da_celula, ult_linha*tamanho_da_celula, GRAY);
    }

    //desenha em azul os eixos x e y;
    DrawLine(eixo_x,cam__y - alt, eixo_x,cam__y + alt, BLUE);
    
    for(int i = prim_linha; i <= ult_linha;i++){
        DrawText(TextFormat("%d", -i), eixo_x, i*tamanho_da_celula, tamanho_da_fonte, BLACK);
    }

    DrawLine(cam__x - larg, eixo_y, cam__x + larg, eixo_y, BLUE);
    for(int i = prim_col;i<=ult_col;i++){
        DrawText(TextFormat("%d", i), i*tamanho_da_celula,eixo_y, tamanho_da_fonte, BLACK);
    }

}


int malha(){
    //inicializa o programa;
    InitWindow(800, 600, "grid");
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    
    ToggleFullscreen();
    
    SetTargetFPS(60);
    //define altura e largura da tela para evitar gastar tmpo de processamento a cada vez que chamar um função
    const int larg = GetScreenWidth();
    const int alt = GetScreenHeight();

    //define velocidade padrão de testes;
    const float speed = 10.0f;
    
    //definições de câmera;

    Camera2D cam = { 0 };
    
    cam.target = Vector2{0.0f, 0.0f};

    cam.offset = {GetScreenWidth()/2.0f, GetScreenHeight()/2.0f};

    cam.zoom = 1.0f;
    
    //posição inicial dos eixos x e y da malha quadriculada

    //define eixos x e y por padrão em uma coordenada imutável pelo deslocamento da câmera    
    const int eixo_x = floor(cam.target.x/tamanho_da_celula) - 1;
    const int eixo_y = floor(cam.target.y/tamanho_da_celula) - 1;

    while (!WindowShouldClose()){
        
        //movmento da câmera;
        camera_move(speed, cam.target.x, cam.target.y);        


        //linas e colunas base para a geração do desenho do quadriculado e orientação dos eixos;
        int prim_col = floor((cam.target.x - larg/2.0f)/tamanho_da_celula) - 1;
        int ult_col = ceil((cam.target.x + larg/2.0f)/tamanho_da_celula) + 1;
        int prim_linha = floor((cam.target.y - alt/2.0f)/tamanho_da_celula) - 1;
        int ult_linha = ceil((cam.target.y + alt/2.0f)/tamanho_da_celula) + 1;



        BeginDrawing();


        ClearBackground(RAYWHITE);

        BeginMode2D(cam);

        //desenha a malha quadriculada ao longo da tela infinitamente, junto dos eixos x e y;
        desenho_malha(
        prim_linha, 
        prim_col, 
        ult_linha, 
        ult_col, 
        eixo_x, 
        eixo_y, 
        alt, 
        larg, 
        cam.target.y, 
        cam.target.x
        );
        
        EndMode2D();
        
        EndDrawing();
    }

    CloseWindow();

return 0;
}