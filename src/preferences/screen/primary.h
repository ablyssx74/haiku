/*
 * Copyright 2026 ablyssx74
 * Distributed under the terms of the MIT License.
 */
// The primary monitor of a combined desktop, kept by the graphics driver (tunneled like "Swap displays").
#ifndef SCREEN_PRIMARY_H
#define SCREEN_PRIMARY_H

#include <SupportDefs.h>

class BScreen;

status_t GetPrimaryRight(BScreen* screen, bool* right);
status_t SetPrimaryRight(BScreen* screen, bool right);

#endif
