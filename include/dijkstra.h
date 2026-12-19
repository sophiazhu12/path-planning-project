#pragma once
#include "grid.h"

// Dijkstra（基于优先队列，四邻接、单位移动代价）
SearchResult solveDijkstra(const GridMap& map, Point start, Point goal);
