/* Peracetic is a non-standard C stdlib.
 * Copyright (C) 2026 lllichlet
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/*
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |  P e r a c e t i c                                                         |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * flag.h — program exit status macros.
 *
 * Provides portable, readable names for the two standard program exit codes:
 * EXIT_SUCCESS (0) and EXIT_FAILURE (1).  These are the values expected by
 * the host operating system and are suitable for return from main() or
 * as arguments to exit().
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_FLAG_H
#define PERATIC_FLAG_H

/* ==========================================================================
 * EXIT_SUCCESS
 *
 * The program completed successfully.
 * ========================================================================== */

#define EXIT_SUCCESS 0 /* The program completed successfully */

/* ==========================================================================
 * EXIT_FAILURE
 *
 * The program completed with failure.
 * ========================================================================== */

#define EXIT_FAILURE 1 /* The program completed with failure */

#endif
