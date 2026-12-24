#ifndef NZ_CONTROL_H
#define NZ_CONTROL_H

#include "nz_config.h"
#include "nz_engine.h"
#include "nz_types.h"

typedef struct {
  void (*write)(void *user, const char *data, size_t len);
  void *user;
} nz_control_io_t;

typedef struct {
  nz_engine_t *engine;
  nz_control_io_t io;
  char line[NZ_CTRL_LINE_MAX + 1u];
  size_t length;
  bool overflow;
  bool initialized;
} nz_control_t;

nz_result_t nz_control_init(nz_control_t *control, nz_engine_t *engine,
                            nz_control_io_t io);
void nz_control_feed(nz_control_t *control, const uint8_t *bytes, size_t len);
void nz_control_greet(nz_control_t *control);

#endif
