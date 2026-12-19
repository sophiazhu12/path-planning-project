#pragma once
#include "grid.h"

// A*（基于优先队列 + 曼哈顿距离启发式，四邻接、单位移动代价）
SearchResult solveAStar(const GridMap& map, Point start, Point goal);
