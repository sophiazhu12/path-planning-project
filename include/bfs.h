#pragma once
#include "grid.h"

// BFS（基于队列，四邻接、单位移动代价）
SearchResult solveBFS(const GridMap& map, Point start, Point goal);
