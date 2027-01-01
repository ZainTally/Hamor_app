#pragma once
const float SEA_Y = -0.5f;
void  initSeafloor();
void  drawBaseSeafloor();
void  drawSea(float time);                 // ترسم بعد كل الأجسام الصلبة
float terrainHeight(float x, float z);
bool  sceneryHit(float x, float z, float r);
