/* Copyright (c) 2025 Otto Link. Distributed under the terms of the GNU General Public
   License. The full license is in the file LICENSE, distributed with this software. */
#include "qtr/windows_patch.hpp"

#include <cstdlib>
#include <stdexcept>

#include <QOpenGLFunctions>

#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#include "qtr/config.hpp"
#include "qtr/imgui_widgets.hpp"
#include "qtr/logger.hpp"
#include "qtr/mesh.hpp"
#include "qtr/primitives.hpp"
#include "qtr/render_widget.hpp"
#include "qtr/utils.hpp"

namespace qtr
{

void RenderWidget::paintGL()
{
  if (!this->initial_gl_done)
    return;

  if (QOpenGLContext::currentContext() != this->context())
    this->makeCurrent();

  // QTR_FRAME_STATS=1: redraw continuously and log the mean frame time
  // (CPU submission + GPU completion) every 120 frames
  static const bool frame_stats = std::getenv("QTR_FRAME_STATS") != nullptr;
  QElapsedTimer     frame_timer_stats;
  if (frame_stats)
    frame_timer_stats.start();

  this->update_time();
  this->update_light();
  this->update_camera();

  // scene and UI
  switch (this->render_type)
  {
  case RenderType::RENDER_2D:
    this->render_scene_render_2d();
    this->render_ui_render_2d();
    break;
    //
  case RenderType::RENDER_3D:
    this->render_scene_render_3d();
    this->render_ui_render_3d();
    break;
  }

  if (frame_stats)
  {
    glFinish();

    static double sum_ms = 0.0;
    static int    frames = 0;
    sum_ms += frame_timer_stats.nsecsElapsed() * 1e-6;
    if (++frames == 120)
    {
      const float dpr = this->devicePixelRatioF();
      qtr::Logger::log()->info("frame stats: {:.2f} ms/frame over {} frames, {} x {} px",
                               sum_ms / frames,
                               frames,
                               int(this->width() * dpr),
                               int(this->height() * dpr));
      sum_ms = 0.0;
      frames = 0;
    }
    this->need_update = true;
  }

  // NOTE: do NOT call doneCurrent() here. paintGL() is a Qt override; Qt keeps
  // the GL context current after it returns to run invalidateFboAfterPainting()
  // (glInvalidateFramebuffer). Releasing the context here leaves
  // QOpenGLContext::currentContext()==nullptr and crashes inside Qt 6.11.
}

} // namespace qtr
