/* xsane -- a graphical (X11, gtk) scanner-oriented SANE frontend

   xsane.c

   Oliver Rauch <Oliver.Rauch@rauch-domain.de>
   Copyright (C) 1998-2010 Oliver Rauch
   This file is part of the XSANE package.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.  */ 

/* ---------------------------------------------------------------------------------------------------------------------- */

#include "xsane.h"
#include "xsane-back-gtk.h"
#include "xsane-front-gtk.h"
#include "xsane-preview.h"
#include "xsane-save.h"
#include "xsane-gamma.h"
#include "xsane-setup.h"
#include "xsane-scan.h"
#include "xsane-multipage-project.h"
#include "xsane-fax-project.h"
#include "xsane-email-project.h"
#include "xsane-rc-io.h"
#include "xsane-device-preferences.h"
#include "xsane-preferences.h"
#include "xsane-icons.h"
#include "xsane-batch-scan.h"

#ifdef HAVE_LIBPNG
#ifdef HAVE_LIBZ
#include <png.h>
#include <zlib.h>
#endif
#endif

#include <sys/wait.h>

#include <stdarg.h>

/* ---------------------------------------------------------------------------------------------------------------------- */

struct option long_options[] =
{
  {"help", no_argument, 0, 'h'},
  {"version", no_argument, 0, 'v'},
  {"license", no_argument, 0, 'l'},
  {"device-settings", required_argument, 0, 'd'},
  {"xsane-rc", required_argument, 0, 'r'},
  {"save", no_argument, 0, 's'},
  {"viewer", no_argument, 0, 'V'},
  {"copy", no_argument, 0, 'c'},
  {"fax", no_argument, 0, 'f'},
  {"multipage", no_argument, 0, 'm'},
#ifdef XSANE_ACTIVATE_EMAIL
  {"email", no_argument, 0, 'e'},
#endif
  {"no-mode-selection", no_argument, 0, 'n'},
  {"Fixed", no_argument, 0, 'F'},
  {"Resizable", no_argument, 0, 'R'},
  {"print-filenames", no_argument, 0, 'p'},
  {"force-filename", required_argument, 0, 'N'},
  {0, }
};

/* ---------------------------------------------------------------------------------------------------------------------- */

static const pref_default_preset_area_t pref_default_preset_area[] =
{
 { MENU_ITEM_SURFACE_FULL_SIZE, 0,      0,      INF,    INF },
 { MENU_ITEM_SURFACE_DIN_A3P,   0,      0,      296.98, 420.0 },
 { MENU_ITEM_SURFACE_DIN_A3L,   0,      0,      420.0,  296.98 },
 { MENU_ITEM_SURFACE_DIN_A4P,   0,      0,      210.0,  296.98 },
 { MENU_ITEM_SURFACE_DIN_A4L,   0,      0,      296.98, 210.0 },
 { MENU_ITEM_SURFACE_DIN_A5P,   0,      0,      148.5,  210.0 },
 { MENU_ITEM_SURFACE_DIN_A5L,   0,      0,      210.0,  148.5 },
 { MENU_ITEM_SURFACE_13cmx18cm, 0,      0,      130.0,  180.0 },
 { MENU_ITEM_SURFACE_18cmx13cm, 0,      0,      180.0,  130.0 },
 { MENU_ITEM_SURFACE_10cmx15cm, 0,      0,      100.0,  150.0 },
 { MENU_ITEM_SURFACE_15cmx10cm, 0,      0,      150.0,  100.0 },
 { MENU_ITEM_SURFACE_9cmx13cm,  0,      0,      90.0,   130.0 },
 { MENU_ITEM_SURFACE_13cmx9cm,  0,      0,      130.0,  90.0 },
 { MENU_ITEM_SURFACE_legal_P,   0,      0,      215.9,  355.6 },
 { MENU_ITEM_SURFACE_legal_L,   0,      0,      355.6,  215.9 },
 { MENU_ITEM_SURFACE_letter_P,  0,      0,      215.9,  279.4 },
 { MENU_ITEM_SURFACE_letter_L,  0,      0,      279.4,  215.9 },
};

/* ---------------------------------------------------------------------------------------------------------------------- */

static const Preferences_medium_t pref_default_medium[]=
{
/* medium				shadow                  highlight                gamma                negative */
/* name					gray  red   green blue  gray  red   green blue   gray  red   gren  blue */
 { MENU_ITEM_MEDIUM_FULL_COLOR_RANGE,	 0.0,  0.0,  0.0,  0.0, 100.0,100.0,100.0,100.0, 1.00, 1.00, 1.00, 1.00 , 0},
 { MENU_ITEM_MEDIUM_SLIDE,		 0.0,  0.0,  0.0,  0.0,  40.0, 40.0, 40.0, 40.0, 1.00, 1.00, 1.00, 1.00 , 0},
 { MENU_ITEM_MEDIUM_STANDARD_NEG,	 0.0,  7.0,  1.0,  0.0,  66.0, 66.0, 33.0, 16.0, 1.00, 1.00, 1.00, 1.00 , 1},
 { MENU_ITEM_MEDIUM_AGFA_NEG,		 0.0,  6.0,  2.0,  0.0,  31.0, 61.0, 24.0, 13.0, 1.00, 1.00, 1.00, 1.00 , 1},
 { MENU_ITEM_MEDIUM_AGFA_NEG_XRG200_4,	 0.0, 12.0,  2.0,  1.6,  35.0, 61.5, 21.5, 14.5, 1.00, 0.80, 0.67, 0.60 , 1},
 { MENU_ITEM_MEDIUM_AGFA_NEG_HDC_100,	 0.0,  3.5,  1.0,  0.5,  26.5, 53.5, 22.0, 17.0, 1.00, 0.79, 0.65, 0.60 , 1},
 { MENU_ITEM_MEDIUM_FUJI_NEG,		 0.0,  7.0,  1.0,  0.0,  32.0, 64.0, 33.0, 16.0, 1.00, 1.00, 1.00, 1.00 , 1},
 { MENU_ITEM_MEDIUM_KODAK_NEG,		 0.0,  9.0,  2.0,  0.0,  27.0, 54.0, 18.0, 12.0, 1.00, 1.00, 1.00, 1.00 , 1},
 { MENU_ITEM_MEDIUM_KONICA_NEG,		 0.0,  3.0,  0.0,  0.0,  25.0, 38.0, 21.0, 14.0, 1.00, 1.00, 1.00, 1.00 , 1},
 { MENU_ITEM_MEDIUM_KONICA_NEG_VX_100,	 0.0,  2.0,  0.0,  0.0,  25.0, 46.0, 22.0, 13.5, 1.00, 0.74, 0.56, 0.53 , 1},
 { MENU_ITEM_MEDIUM_ROSSMANN_NEG_HR_100, 0.0,  7.0,  1.0,  1.6,  26.5, 58.0, 25.5, 19.0, 1.00, 0.54, 0.43, 0.41 , 1}
};

/* ---------------------------------------------------------------------------------------------------------------------- */

const Modus_Accel modus_accel[6] = {
  { XSANE_VIEWER,    GDK_KEY_V, GDK_CONTROL_MASK},
  { XSANE_SAVE,      GDK_KEY_S, GDK_CONTROL_MASK},
  { XSANE_COPY,      GDK_KEY_C, GDK_CONTROL_MASK},
  { XSANE_MULTIPAGE, GDK_KEY_M, GDK_CONTROL_MASK},
  { XSANE_FAX,       GDK_KEY_F, GDK_CONTROL_MASK},
  { XSANE_EMAIL,     GDK_KEY_E, GDK_CONTROL_MASK}
};

/* ---------------------------------------------------------------------------------------------------------------------- */

int DBG_LEVEL = 0;
static guint xsane_resolution_timer = 0;

/* ---------------------------------------------------------------------------------------------------------------------- */

struct Xsane xsane;				/* most xsane dependant values */

/* ---------------------------------------------------------------------------------------------------------------------- */

#define XSANE_GTK_NAME_RESOLUTION   "GtkMenuResolution"
#define XSANE_GTK_NAME_X_RESOLUTION "GtkMenuXResolution"
#define XSANE_GTK_NAME_Y_RESOLUTION "GtkMenuYResolution"

/* ---------------------------------------------------------------------------------------------------------------------- */

/* forward declarations: */

static void xsane_zoom_update(GtkAdjustment *adj_data, double *val);
static void xsane_resolution_scale_update(GtkAdjustment *adj_data, double *val);
static void xsane_threshold_changed(void);
static void xsane_gamma_changed(GtkAdjustment *adj_data, double *val);
static void xsane_set_modus_defaults(void);
static void xsane_modus_callback(GtkWidget *xsane_parent, gpointer data);
static void xsane_enhancement_rgb_default_callback(GtkWidget *widget);
static void xsane_enhancement_negative_callback(GtkWidget *widget);
static void xsane_auto_enhancement_callback(GtkWidget *widget);
static void xsane_show_standard_options_callback(GtkWidget *widget);
static void xsane_show_advanced_options_callback(GtkWidget *widget);
static void xsane_show_histogram_callback(GtkWidget *widget);
#ifdef HAVE_WORKING_GTK_GAMMACURVE
static void xsane_show_gamma_callback(GtkWidget *widget);
#endif
static void xsane_show_batch_scan_callback(GtkWidget *widget);
static void xsane_printer_callback(GtkWidget *widget, gpointer data);
void xsane_pref_save(void);
static int xsane_pref_restore(void);
static void xsane_pref_save_media(void);
static void xsane_pref_restore_media(void);
static RETSIGTYPE xsane_quit_handler(int signal);
static RETSIGTYPE xsane_sigchld_handler(int signal);
static void xsane_quit(void);
static void xsane_exit(void);
static gint xsane_standard_option_win_delete(GtkWidget *widget, gpointer data);
static gint xsane_advanced_option_win_delete(GtkWidget *widget, gpointer data);
static gint xsane_scan_win_delete(GtkWidget *w, gpointer data);
static gint xsane_preview_window_destroyed(GtkWidget *widget, gpointer call_data);
static void xsane_show_preview_callback(GtkWidget * widget, gpointer call_data);
static GtkWidget *xsane_files_build_menu(void);
static gint xsane_medium_context_menu_callback(GdkEvent *event);
static void xsane_set_medium_callback(GtkWidget *widget, gpointer data);
static void xsane_set_pref_unit_callback(GtkWidget *widget, gpointer data);
static void xsane_edit_medium_definition_callback(GtkWidget *widget, gpointer data);
#if 0 // not available in gtk3
static void xsane_set_update_policy_callback(GtkWidget *widget, gpointer data);
#endif
static gint xsane_close_info_callback(GtkWidget *widget, gpointer data);
static void xsane_info_dialog(GtkWidget *widget, gpointer data);
static void xsane_about_dialog(GtkWidget *widget, gpointer data);
static void xsane_about_translation_dialog(GtkWidget *widget, gpointer data);
static void xsane_pref_toggle_tooltips(GtkWidget *widget, gpointer data);
static void xsane_show_eula(GtkWidget *widget, gpointer data);
static void xsane_show_gpl(GtkWidget *widget, gpointer data);
static void xsane_show_doc(GtkWidget *widget, gpointer data);
static GtkWidget *xsane_view_build_menu(void);
static GtkWidget *xsane_window_build_menu(void);
static GtkWidget *xsane_preferences_build_menu(void);
static GtkWidget *xsane_help_build_menu(void);
static void xsane_device_dialog(void);
static void xsane_choose_dialog_ok_callback(void);
static void xsane_select_device_by_key_callback(GtkWidget * widget, gpointer data);
static int xsane_select_device_by_mouse_callback(GtkWidget * widget, GdkEventButton *event, gpointer data);
static void xsane_choose_device(void);
static void xsane_usage(void);
static int xsane_init(int argc, char **argv);
void xsane_interface(int argc, char **argv);
int main(int argc, char ** argv);

/* ---------------------------------------------------------------------------------------------------------------------- */

#ifndef __GNUC__
void xsane_debug_message(int level, const char *fmt, ...)
{
  if (DBG_LEVEL >= level)
  {
    va_list ap;
    fprintf(stderr, "[xsane] ");
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
  }
}
#endif

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_threshold_changed()
{
  DBG(DBG_proc, "xsane_threshold_changed\n");

  if (xsane.param.depth == 1) /* lineart mode */
  {
    if ( (xsane.lineart_mode == XSANE_LINEART_GRAYSCALE) || (xsane.lineart_mode == XSANE_LINEART_XSANE) )
    {
     const SANE_Option_Descriptor *opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.threshold);

      if (opt)
      {
       SANE_Word threshold_value;
       double threshold = xsane.threshold * xsane.threshold_mul + xsane.threshold_off;

        if (opt->type == SANE_TYPE_FIXED)
        {
          threshold_value = SANE_FIX(threshold);
        }
        else
        {
          threshold_value = (int) threshold;
        }

        xsane_back_gtk_set_option(xsane.well_known.threshold, &threshold_value, SANE_ACTION_SET_VALUE);
      }
    }
  }
}
/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_gamma_changed(GtkAdjustment *adj_data, double *val)
{
  DBG(DBG_proc, "xsane_gamma_changed\n");

  *val = gtk_adjustment_get_value(adj_data);

  if (!xsane.block_enhancement_update)
  {
    xsane_enhancement_by_gamma();
    xsane_threshold_changed();
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_set_modus_defaults(void)
{
  DBG(DBG_proc, "xsane_set_modus_defaults\n");

  if (xsane.mode == XSANE_GIMP_EXTENSION)
  {
    xsane_define_maximum_output_size();
  }
  else switch(xsane.xsane_mode)
  {
    case XSANE_VIEWER:
      xsane_define_maximum_output_size();
     break;

    case XSANE_SAVE:
      xsane_define_maximum_output_size();
     break;

    case XSANE_COPY: /* set zoomfactor to 1.0 and select full preview area */
      {
       int printer_resolution;

        switch (xsane.param.format)
        {
          case SANE_FRAME_GRAY:
            if (xsane.param.depth == 1)
            {
              printer_resolution = preferences.printer[preferences.printernr]->lineart_resolution;
            }
            else
            {
              printer_resolution = preferences.printer[preferences.printernr]->grayscale_resolution;
            }
          break;

          case SANE_FRAME_RGB:
          case SANE_FRAME_RED:
          case SANE_FRAME_GREEN:
          case SANE_FRAME_BLUE:
          default:
            printer_resolution = preferences.printer[preferences.printernr]->color_resolution;
          break;
        }    
        xsane.zoom   = 1.0;

        xsane.resolution   = xsane.zoom * printer_resolution;
        xsane.resolution_x = xsane.zoom * printer_resolution;
        xsane.resolution_y = xsane.zoom * printer_resolution;

        xsane_set_all_resolutions();
        xsane_define_maximum_output_size(); /* must come before select_full_preview_area */
        preview_select_full_preview_area(xsane.preview);
      }
     break;

    case XSANE_FAX:
      /* select full preview area */
      xsane_define_maximum_output_size(); /* must come before select_full_preview_area */
      preview_select_full_preview_area(xsane.preview);
     break;

    case XSANE_EMAIL:
      xsane_define_maximum_output_size();
     break;

    default:
      xsane_define_maximum_output_size();
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gboolean xsane_modus_rebuild_func(gpointer user_data) {

  DBG(DBG_proc, "modus_rebuild_func\n");

  xsane_project_dialog_close(); /* close project dialog when one is open */
  xsane_set_modus_defaults(); /* set defaults and maximum output size */
  xsane_refresh_dialog();

  /* make sure dialogs are rebuild, otherwise we can get in trouble */ // do we still need this?
  while (gtk_events_pending())
  {
    gtk_main_iteration();
  }

 return FALSE; // remove as event
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_modus_callback(GtkWidget *xsane_parent, gpointer data)
{
  GValue value=G_VALUE_INIT;
  DBG(DBG_proc, "xsane_modus_callback\n");

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(xsane_parent));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(xsane_parent), &iter);
  gtk_tree_model_get_value(model, &iter, 2, &value);
  gint modus = g_value_get_int(&value);
  g_value_unset(&value);

  xsane.xsane_mode = modus;
  preferences.xsane_mode = modus;

  if ((xsane.xsane_mode == XSANE_SAVE) || (xsane.xsane_mode == XSANE_VIEWER) || (xsane.xsane_mode == XSANE_COPY))
  {
    gtk_widget_set_sensitive(GTK_WIDGET(xsane.start_button), TRUE); 
  }

#ifdef XSANE_ACTIVATE_EMAIL
  if (xsane.xsane_mode != XSANE_EMAIL)
  {
    if (xsane.email_project_save)
    {
      xsane.email_project_save = 0;
      xsane_email_project_save();
    }
  }
#endif

  g_idle_add(xsane_modus_rebuild_func, NULL);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_enhancement_rgb_default_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_enhancement_rgb_default_callback\n");

  xsane.enhancement_rgb_default = (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget)));

  if (xsane.enhancement_rgb_default)
  {
    xsane.gamma_red        = 1.0;
    xsane.gamma_green      = 1.0;
    xsane.gamma_blue       = 1.0;

    xsane.brightness_red   = 0.0;
    xsane.brightness_green = 0.0;
    xsane.brightness_blue  = 0.0;

    xsane.contrast_red     = 0.0;
    xsane.contrast_green   = 0.0;
    xsane.contrast_blue    = 0.0;

    xsane.slider_red.value[0] =   0.0;
    xsane.slider_red.value[1] =  50.0;
    xsane.slider_red.value[2] = 100.0;

    xsane.slider_green.value[0] =   0.0;
    xsane.slider_green.value[1] =  50.0;
    xsane.slider_green.value[2] = 100.0;

    xsane.slider_blue.value[0] =   0.0;
    xsane.slider_blue.value[1] =  50.0;
    xsane.slider_blue.value[2] = 100.0;
  }
  else
  {
    xsane.slider_red.value[0] = xsane.slider_gray.value[0];
    xsane.slider_red.value[1] = xsane.slider_gray.value[1];
    xsane.slider_red.value[2] = xsane.slider_gray.value[2];

    xsane.slider_green.value[0] = xsane.slider_gray.value[0];
    xsane.slider_green.value[1] = xsane.slider_gray.value[1];
    xsane.slider_green.value[2] = xsane.slider_gray.value[2];

    xsane.slider_blue.value[0] = xsane.slider_gray.value[0];
    xsane.slider_blue.value[1] = xsane.slider_gray.value[1];
    xsane.slider_blue.value[2] = xsane.slider_gray.value[2];
  }

  xsane_update_sliders();
  xsane_update_gamma_curve(FALSE);
  xsane_refresh_dialog();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_enhancement_negative_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_enhancement_negative_callback\n");

  if (xsane.negative != (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget))))
  {
    double v0 = xsane.slider_gray.value[0];
    xsane.slider_gray.value[0] = 100.0 - xsane.slider_gray.value[2];
    xsane.slider_gray.value[1] = 100.0 - xsane.slider_gray.value[1];
    xsane.slider_gray.value[2] = 100.0 - v0;

    if (!xsane.enhancement_rgb_default)
    {
      v0 = xsane.slider_red.value[0];
      xsane.slider_red.value[0] = 100.0 - xsane.slider_red.value[2];
      xsane.slider_red.value[1] = 100.0 - xsane.slider_red.value[1];
      xsane.slider_red.value[2] = 100.0 - v0;

      v0 = xsane.slider_green.value[0];
      xsane.slider_green.value[0] = 100.0 - xsane.slider_green.value[2];
      xsane.slider_green.value[1] = 100.0 - xsane.slider_green.value[1];
      xsane.slider_green.value[2] = 100.0 - v0;

      v0 = xsane.slider_blue.value[0];
      xsane.slider_blue.value[0] = 100.0 - xsane.slider_blue.value[2];
      xsane.slider_blue.value[1] = 100.0 - xsane.slider_blue.value[1];
      xsane.slider_blue.value[2] = 100.0 - v0;
    }
  }

  xsane.negative = (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget)));

  xsane_update_sliders();
  xsane_enhancement_by_histogram(TRUE);
  xsane_update_gamma_curve(TRUE /* update raw */);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_auto_enhancement_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_auto_enhancement_callback\n");

  xsane_calculate_raw_histogram();

  xsane_set_auto_enhancement();

  xsane_enhancement_by_histogram(preferences.auto_enhance_gamma);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_standard_options_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_show_standard_options_callback\n");

  preferences.show_standard_options = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  if (preferences.show_standard_options)
  {
    gtk_widget_show(xsane.standard_options_dialog);
  }
  else
  {
    gtk_widget_hide(xsane.standard_options_dialog);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_advanced_options_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_show_advanced_options_callback\n");

  preferences.show_advanced_options = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  if (preferences.show_advanced_options)
  {
    gtk_widget_show(xsane.advanced_options_dialog);
  }
  else
  {
    gtk_widget_hide(xsane.advanced_options_dialog);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_resolution_list_callback(GtkWidget *widget)
{
  DBG(DBG_proc, "xsane_show_resolution_list_callback\n");

  preferences.show_resolution_list = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);

  xsane_refresh_dialog();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_histogram_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_show_histogram_callback\n");

  preferences.show_histogram = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  if (preferences.show_histogram)
  {
    xsane_update_histogram(TRUE /* update raw */);
    gtk_widget_show(xsane.histogram_dialog);
  }
  else
  {
    gtk_widget_hide(xsane.histogram_dialog);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

#ifdef HAVE_WORKING_GTK_GAMMACURVE
static void xsane_show_gamma_callback(GtkWidget *widget)
{
  DBG(DBG_proc, "xsane_show_gamma_callback\n");

  preferences.show_gamma = (GTK_CHECK_MENU_ITEM(widget)->active != 0);
  if (preferences.show_gamma)
  {
    xsane_update_gamma_dialog();
    gtk_widget_show(xsane.gamma_dialog);
  }
  else
  {
    gtk_widget_hide(xsane.gamma_dialog);
  }
}
#endif

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_batch_scan_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_show_batch_scan_callback\n");

  preferences.show_batch_scan = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  if (preferences.show_batch_scan)
  {
    gtk_widget_show(xsane.batch_scan_dialog);
  }
  else
  {
    gtk_widget_hide(xsane.batch_scan_dialog);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_paper_orientation_callback(GtkWidget *widget, gpointer data)
{
  GValue value=G_VALUE_INIT;

  DBG(DBG_proc, "xsane_paper_orientation_callback\n");

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 1, &value);

  preferences.paper_orientation = g_value_get_int(&value);

  g_value_unset(&value);

  xsane_define_maximum_output_size();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gboolean xsane_printer_rebuild_func(gpointer user_data) {

  DBG(DBG_proc, "xsane_printer_rebuild_func\n");

  xsane_set_all_resolutions();
  xsane_define_maximum_output_size();
  xsane_back_gtk_refresh_dialog();

  return FALSE; // remove as event
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_printer_callback(GtkWidget *widget, gpointer data)
{
  int printer_resolution;
  GValue value=G_VALUE_INIT;

  DBG(DBG_proc, "xsane_printer_callback\n");

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 2, &value);
  preferences.printernr = g_value_get_int(&value);
  g_value_unset(&value);

  switch (xsane.param.format)
  {
    case SANE_FRAME_GRAY:
      if (xsane.param.depth == 1)
      {
        printer_resolution = preferences.printer[preferences.printernr]->lineart_resolution;
      }
      else
      {
        printer_resolution = preferences.printer[preferences.printernr]->grayscale_resolution;
      }
    break;

    case SANE_FRAME_RGB:
    case SANE_FRAME_RED:
    case SANE_FRAME_GREEN:
    case SANE_FRAME_BLUE:
    default:
      printer_resolution = preferences.printer[preferences.printernr]->color_resolution;
    break;
  }       

  xsane.resolution   = xsane.zoom * printer_resolution;
  xsane.resolution_x = xsane.zoom * printer_resolution;
  xsane.resolution_y = xsane.zoom * printer_resolution;

  g_idle_add(xsane_printer_rebuild_func, NULL);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gboolean xsane_resolution_timer_callback(gpointer data)
{
 GtkAdjustment *adj = GTK_ADJUSTMENT(data);

  if ((adj) && (!preferences.show_resolution_list)) /* make sure adjustment is valid */
  {
   double val = gtk_adjustment_get_value(adj);

    gtk_adjustment_set_value(adj, gtk_adjustment_get_value(adj) + 1.0); /* we need this to make sure that set_value really redraws the widgets */
    gtk_adjustment_set_value(adj, val);
  }

  g_source_remove(xsane_resolution_timer);
  xsane_resolution_timer = 0;

 return FALSE; /* stop timeout */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_resolution_scale_update(GtkAdjustment *adj, double *val)
{
/* gtk does not make sure that the value is quantisized correct */
  double diff, old, new, quant;

  DBG(DBG_proc, "xsane_resolution_scale_update\n");

  quant = gtk_adjustment_get_step_increment(adj);

  if (quant != 0)
  {
    new = gtk_adjustment_get_value(adj);
    old = *val;
    diff = quant*((int) ((new - old)/quant));

    *val = old + diff;
    gtk_adjustment_set_value(adj, *val);

#ifndef _WIN32
    /* the resolution slider gets almost unusable when we do this with win32 */
    if (xsane_resolution_timer)
    {
      g_source_remove(xsane_resolution_timer);
      xsane_resolution_timer = 0;
    }
    xsane_resolution_timer = g_timeout_add(XSANE_HOLD_TIME, xsane_resolution_timer_callback, (gpointer) adj);
#endif
  }
  else
  {
    *val = gtk_adjustment_get_value(adj);
  }

  xsane_set_all_resolutions();
  xsane_update_param(0);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_resolution_list_callback(GtkWidget *widget, gpointer data)
{
  SANE_Word val;
  const gchar *name = gtk_widget_get_name(widget);
  int printer_resolution;
  GValue value=G_VALUE_INIT;

  DBG(DBG_proc, "xsane_resolution_list_callback\n");
  DBG(DBG_info, "widget name: %s\n", name);

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 1, &value);
  MenuItem *menu_item = g_value_get_pointer(&value);
  g_value_unset(&value);


  switch (xsane.param.format)
  {
    case SANE_FRAME_GRAY:
      if (xsane.param.depth == 1)
      {
        printer_resolution = preferences.printer[preferences.printernr]->lineart_resolution;
      }
      else
      {
        printer_resolution = preferences.printer[preferences.printernr]->grayscale_resolution;
      }
    break;

    case SANE_FRAME_RGB:
    case SANE_FRAME_RED:
    case SANE_FRAME_GREEN:
    case SANE_FRAME_BLUE:
    default:
      printer_resolution = preferences.printer[preferences.printernr]->color_resolution;
    break;
  }       

  sscanf(menu_item->label, "%d", &val);

  if (!strcmp(name, XSANE_GTK_NAME_RESOLUTION))
  {
    xsane.resolution   = val;
    xsane.resolution_x = val;
    xsane.resolution_y = val;

    xsane_set_resolution(xsane.well_known.dpi,   xsane.resolution);
    xsane_set_resolution(xsane.well_known.dpi_x, xsane.resolution_x);
    xsane_set_resolution(xsane.well_known.dpi_y, xsane.resolution_y);

    xsane.zoom   = xsane.resolution   / printer_resolution;
  }
  else if (!strcmp(name, XSANE_GTK_NAME_X_RESOLUTION))
  {
    xsane.resolution   = val;
    xsane.resolution_x = val;
    xsane_set_resolution(xsane.well_known.dpi_x, xsane.resolution_x);
    xsane.zoom = xsane.resolution / printer_resolution;
  }
  else if (!strcmp(name, XSANE_GTK_NAME_Y_RESOLUTION))
  {
    xsane.resolution_y = val;
    xsane_set_resolution(xsane.well_known.dpi_y, xsane.resolution_y);
    xsane.zoom = xsane.resolution / printer_resolution;
  }

  xsane_update_param(0);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_resolution_widget_new(GtkWidget *parent, int well_known_option, double *resolution, const char *image_xpm[],
                                       const gchar *desc, const gchar *widget_name)
{
 GtkWidget *resolution_widget;
 const SANE_Option_Descriptor *opt;

  DBG(DBG_proc, "xsane_resolution_widget_new\n");

  opt = xsane_get_option_descriptor(xsane.dev, well_known_option);

  if (!opt)
  {
    return -1; /* options does not exist */
  }
  else
  {
    if (SANE_OPTION_IS_ACTIVE(opt->cap))
    {
      switch (opt->constraint_type)
      {
        case SANE_CONSTRAINT_RANGE:
        {
         double quant= 0.0;
         double min  = 0.0;
         double max  = 0.0;
         double val  = 0.0;
         SANE_Word value;

          gtk_widget_set_sensitive(xsane.show_resolution_list_widget, TRUE); 
          xsane_control_option(xsane.dev, well_known_option, SANE_ACTION_GET_VALUE, &value, 0); 

          switch (opt->type)
          {
            case SANE_TYPE_INT:
              min   = opt->constraint.range->min;
              max   = opt->constraint.range->max;
              quant = opt->constraint.range->quant;
              val   = value;
            break;

            case SANE_TYPE_FIXED:
              min   = SANE_UNFIX(opt->constraint.range->min);
              max   = SANE_UNFIX(opt->constraint.range->max);
              quant = SANE_UNFIX(opt->constraint.range->quant);
              val   = SANE_UNFIX(value);
            break;

            default:
              DBG(DBG_error, "resolution_widget_new: %s %d\n", ERR_UNKNOWN_TYPE, opt->type);
          }

          if (quant == 0)
          {
            quant = 1.0;
          }

          *resolution = val; /* set backend predefined value */

          if (!preferences.show_resolution_list) /* user wants slider */ 
          {
            xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(parent), image_xpm, desc,
                                        min, max, quant, quant*10, 0, resolution, &resolution_widget,
                                        well_known_option, xsane_resolution_scale_update, SANE_OPTION_IS_SETTABLE(opt->cap));
          }
          else /* user wants list instead of slider */
          {
           SANE_Int max_items = 20;
           char **str_list;
           char str[16];
           int i;
           int j = 0;
           SANE_Word wanted_res;
           SANE_Word res_val = (SANE_Word) max;
           int res = (int) max;
           double mul;

            xsane_control_option(xsane.dev, well_known_option, SANE_ACTION_GET_VALUE, &wanted_res, 0); 
            if (opt->type == SANE_TYPE_FIXED)
            {
              wanted_res = (int) SANE_UNFIX(wanted_res);
            }

            str_list = malloc((size_t) (max_items + 1) * sizeof(str_list[0]));

            sprintf(str, "%d", (int) max);
            str_list[j++] = strdup(str);

            i=9;
            while ((j < max_items) && (res > 50) && (res > min) && (i > 0))
            {
              mul = ((double) i) / (i+1);
              res = (int) (max * mul);
              if  (res/mul == max)
              {
                res = (int) xsane_find_best_resolution(well_known_option, res);
                sprintf(str, "%d", res);
                str_list[j++] = strdup(str);
                if (res >= wanted_res)
                {
                  res_val = res;
                }
              }
              i--;
            }

            i = 3;
            while ((j < max_items) && (res > 50) && (res > min))
            {
              mul = 1.0/i;
              res = (int) (max * mul);
              if (res/mul  == max)
              {
                res = (int) xsane_find_best_resolution(well_known_option, res);
                sprintf(str, "%d", res);
                str_list[j++] = strdup(str);
                if (res >= wanted_res)
                {
                  res_val = res;
                }
              }
              i++;
            }

            str_list[j] = 0;
            sprintf(str, "%d", (int) res_val);

            xsane_combobox_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(parent), image_xpm, desc, str_list, str, opt->constraint_type, &resolution_widget, well_known_option,
                                              xsane_resolution_list_callback, SANE_OPTION_IS_SETTABLE(opt->cap), widget_name);

            free(str_list);
            *resolution = res_val;
            xsane_set_resolution(well_known_option, *resolution);
          }
        }
        break;

        case SANE_CONSTRAINT_WORD_LIST:
        {
         /* use a "list-selection" widget */
         SANE_Int items;
         char **str_list;
         char str[16];
         int j;
         SANE_Word val=0;

          gtk_widget_set_sensitive(xsane.show_resolution_list_widget, FALSE); 

          items = opt->constraint.word_list[0];
          str_list = malloc((size_t) (items + 1) * sizeof(str_list[0]));
          switch (opt->type)
          {
            case SANE_TYPE_INT:
              for (j = 0; j < items; ++j)
              {
                sprintf(str, "%d", opt->constraint.word_list[j + 1]);
                str_list[j] = strdup(str);
              }
              str_list[j] = 0;
              xsane_control_option(xsane.dev, well_known_option, SANE_ACTION_GET_VALUE, &val, 0); 
              val = (SANE_Word) xsane_find_best_resolution(well_known_option, val); /* when backends uses default value not in list or range */
              sprintf(str, "%d", (int) val);
            break;

            case SANE_TYPE_FIXED:
              for (j = 0; j < items; ++j)
              {
                sprintf(str, "%d", (int) SANE_UNFIX(opt->constraint.word_list[j + 1]));
                str_list[j] = strdup(str);
               }
              str_list[j] = 0;
              xsane_control_option(xsane.dev, well_known_option, SANE_ACTION_GET_VALUE, &val, 0); 
              val = (SANE_Word) xsane_find_best_resolution(well_known_option, val); /* when backends uses default value not in list or range */
              sprintf(str, "%d", (int) SANE_UNFIX(val));
            break;

            default:
              DBG(DBG_error, "resolution_word_list_creation: %s %d\n", ERR_UNKNOWN_TYPE, opt->type);
          }


          xsane_combobox_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(parent), image_xpm, desc,
                                            str_list, str, opt->constraint_type, &resolution_widget, well_known_option,
                                            xsane_resolution_list_callback, SANE_OPTION_IS_SETTABLE(opt->cap), widget_name);
          free(str_list);
        }
        break;

        default:
         break;
      }	/* constraint type */

      return 0; /* everything is ok */

    } /* if resolution option active */

    return 1; /* not active */

  } /* if (opt) */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_zoom_update(GtkAdjustment *adj, double *val)
{
 int printer_resolution;

  DBG(DBG_proc, "xsane_zoom_update\n");

  *val=gtk_adjustment_get_value(adj);

  switch (xsane.param.format)
  {
    case SANE_FRAME_GRAY:
      if (xsane.param.depth == 1)
      {
        printer_resolution = preferences.printer[preferences.printernr]->lineart_resolution;
      }
      else
      {
        printer_resolution = preferences.printer[preferences.printernr]->grayscale_resolution;
      }
    break;

    case SANE_FRAME_RGB:
    case SANE_FRAME_RED:
    case SANE_FRAME_GREEN:
    case SANE_FRAME_BLUE:
    default:
      printer_resolution = preferences.printer[preferences.printernr]->color_resolution;
    break;
  }       

  /* update all resolutions */
  xsane.resolution   = xsane.zoom * printer_resolution;
  xsane.resolution_x = xsane.zoom * printer_resolution;
  xsane.resolution_y = xsane.zoom * printer_resolution;

  xsane_set_all_resolutions();

  xsane_update_param(0);

  xsane_define_maximum_output_size();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_get_zoom_range(int printer_resolution, int well_known_option, double *min, double *max)
{
 const SANE_Option_Descriptor *opt;

  DBG(DBG_proc, "xsane_get_zoom_range\n");

  opt = xsane_get_option_descriptor(xsane.dev, well_known_option);
  if (!opt)
  {
    return -1; /* option not available */
  }
  else
  {
    if (SANE_OPTION_IS_ACTIVE(opt->cap))
    {
      xsane_get_bounds_double(opt, min, max);
      *min = *min / printer_resolution;
      *max = *max / printer_resolution;

      return 0; /* everything is ok */
    }
    return 1; /* option not active */
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_zoom_widget_new(GtkWidget *parent)
{
 const SANE_Option_Descriptor *opt;
 int printer_resolution;
 double min = 0.0;
 double max = 0.0;
 double min2 = 0.0;
 double max2 = 0.0;
 int well_known_option = 0;

  DBG(DBG_proc, "xsane_zoom_widget_new\n");

  switch (xsane.param.format)
  {
    case SANE_FRAME_GRAY:
      if (xsane.param.depth == 1)
      {
        printer_resolution = preferences.printer[preferences.printernr]->lineart_resolution;
      }
      else
      {
        printer_resolution = preferences.printer[preferences.printernr]->grayscale_resolution;
      }
    break;

    case SANE_FRAME_RGB:
    case SANE_FRAME_RED:
    case SANE_FRAME_GREEN:
    case SANE_FRAME_BLUE:
    default:
      printer_resolution = preferences.printer[preferences.printernr]->color_resolution;
    break;
  }       

  if (!xsane_get_zoom_range(printer_resolution, xsane.well_known.dpi, &min, &max)) /* we have well_known.dpi: */
  {
    well_known_option = xsane.well_known.dpi;
  }
  else
  {
    if (!xsane_get_zoom_range(printer_resolution, xsane.well_known.dpi_x, &min, &max)) /* we have well.known.dpi_x */
    {
      well_known_option = xsane.well_known.dpi_x;
      if (!xsane_get_zoom_range(printer_resolution, xsane.well_known.dpi_y, &min2, &max2)) /* we have well.known.dpi_y */
      {
        if (min < min2)
        {
          min = min2;
        }

        if (max > max2)
        {
          max = max2;
        }
      }
    }
    else
    {
      return -1; /* no zoom widget created */
    }
  }

  if (min < 0.01)
  {
    min = 0.01;
  }

  opt = xsane_get_option_descriptor(xsane.dev, well_known_option);
  xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(parent), zoom_xpm, DESC_ZOOM, min, max, 0.01, 0.1, 2,
                              &xsane.zoom, &xsane.zoom_widget, well_known_option, xsane_zoom_update,
                              SANE_OPTION_IS_SETTABLE(opt->cap));

  xsane.resolution   = xsane.zoom * printer_resolution;
  xsane.resolution_x = xsane.zoom * printer_resolution;
  xsane.resolution_y = xsane.zoom * printer_resolution;

  xsane_set_all_resolutions();

 return 0; /* everything ok */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_scanmode_combobox_callback(GtkWidget *widget, gpointer data)
{
 int opt_num;
 GValue value=G_VALUE_INIT;

  DBG(DBG_proc, "xsane_scanmode_combobox_callback\n");

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 1, &value);
  MenuItem *menu_item = g_value_get_pointer(&value);
  g_value_unset(&value);
  DialogElement *elem = menu_item->elem;

  opt_num = (int) (elem - xsane.element);
  xsane_back_gtk_set_option(opt_num, menu_item->label, SANE_ACTION_SET_VALUE);

  if (xsane.xsane_mode == XSANE_COPY)
  {
    int printer_resolution;
    switch (xsane.param.format)
    {
      case SANE_FRAME_GRAY:
        if (xsane.param.depth == 1)
        {
          printer_resolution = preferences.printer[preferences.printernr]->lineart_resolution;
        }
        else
        {
          printer_resolution = preferences.printer[preferences.printernr]->grayscale_resolution;
        }
      break;

      case SANE_FRAME_RGB:
      case SANE_FRAME_RED:
      case SANE_FRAME_GREEN:
      case SANE_FRAME_BLUE:
      default:
        printer_resolution = preferences.printer[preferences.printernr]->color_resolution;
      break;
    }

    xsane.resolution   = xsane_find_best_resolution(xsane.well_known.dpi,   xsane.zoom * printer_resolution);
    xsane.resolution_x = xsane_find_best_resolution(xsane.well_known.dpi_x, xsane.zoom * printer_resolution);
    xsane.resolution_y = xsane_find_best_resolution(xsane.well_known.dpi_y, xsane.zoom * printer_resolution);

    xsane_set_all_resolutions(); /* make sure resolution, resolution_x and resolution_y are up to date */
    xsane_back_gtk_refresh_dialog(); /* update resolution - a bit overkill, any better idea? */
    xsane_define_maximum_output_size(); /* draw maximum output frame in preview window if necessary */
  }
}

/* ----------------------------------------------------------------------------------------------------------------- */

#ifdef HAVE_LIBLCMS
static void xsane_cms_function_combobox_callback(GtkWidget *widget, gpointer data)
{
  GValue value=G_VALUE_INIT;

  DBG(DBG_proc, "xsane_cms_function_combobox_callback(%d)\n", preferences.cms_function);

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 1, &value);

  preferences.cms_function = g_value_get_uint(&value);

  g_value_unset(&value);
}
#endif

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_adf_pages_max_callback(GtkWidget *widget, gpointer data)
{
  xsane_update_int(xsane.adf_pages_max_entry, &preferences.adf_pages_max); /* get adf pages maximum */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_modus_add_row(GtkListStore *store, guint modus, gchar *modus_name)
{
  GtkTreeIter iter;
  guint i;

  DBG(DBG_proc, "xsane_modus_add_row\n");
  for (i = 0; i < sizeof(modus_accel)/sizeof(Modus_Accel); ++i) {
    if (modus_accel[i].modus == modus) break;
  }

  gchar *accel = gtk_accelerator_get_label(modus_accel[i].accel_key, modus_accel[i].accel_mods);
  gtk_list_store_append(store, &iter);
  gtk_list_store_set(store, &iter, 0, modus_name, 1, accel, 2, modus, -1);
  g_free(accel);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

GtkWidget *xsane_update_xsane_callback() /* creates the XSane option window */
{
 GtkWidget *hbox;
 GtkWidget *xsane_vbox, *xsane_hbox;
 GtkWidget *xsane_vbox_xsane_modus;
 GtkWidget *xsane_spinbutton;
 GtkWidget *xsane_hbox_xsane_enhancement;
 GtkWidget *xsane_medium_combobox;
 GtkWidget *button;
 GtkWidget *pixmapwidget;
 GdkPixbuf *pixbuf;
 GObject *adjustment;
 int i;

  DBG(DBG_proc, "xsane_update_xsane_callback\n");

  /* xsane main options */

  xsane_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(xsane_hbox), FALSE);
  gtk_widget_show(xsane_hbox);
  xsane_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(xsane_vbox), FALSE);
  gtk_widget_show(xsane_vbox);
/*  gtk_box_pack_start(GTK_BOX(xsane_hbox), xsane_vbox, FALSE, FALSE, 0); */ /* make scales fixed */
  gtk_box_pack_start(GTK_BOX(xsane_hbox), xsane_vbox, TRUE, TRUE, 0); /* make scales sizeable */

  xsane_vbox_xsane_modus = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(xsane_vbox_xsane_modus), FALSE);
  gtk_box_pack_start(GTK_BOX(xsane_vbox), xsane_vbox_xsane_modus, TRUE, TRUE, 0); /* sizeable framehight */
  gtk_widget_show(xsane_vbox_xsane_modus);

  /* ADF pages selection */
  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,5);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), hbox, FALSE, FALSE, 2);
  gtk_widget_show(hbox);

  pixbuf = gdk_pixbuf_new_from_xpm_data(adf_xpm);
  pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
  gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
  g_object_unref(pixbuf);
  gtk_widget_show(pixmapwidget);

  /* adf pages maximum */
  adjustment = G_OBJECT(gtk_adjustment_new(preferences.adf_pages_max, 1, 9999, 1, 10, 0));
  xsane_spinbutton = gtk_spin_button_new(GTK_ADJUSTMENT(adjustment), 0, 0);
  gtk_widget_set_size_request(xsane_spinbutton, 55, -1);
  gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(xsane_spinbutton), FALSE);
  xsane_back_gtk_set_tooltip(xsane_spinbutton, DESC_ADF_PAGES_MAX);
  g_signal_connect(G_OBJECT(xsane_spinbutton), "changed", G_CALLBACK(xsane_adf_pages_max_callback), NULL);
  xsane.adf_pages_max_entry = xsane_spinbutton;
  gtk_box_pack_start(GTK_BOX(hbox), xsane_spinbutton, FALSE, FALSE, 5);
  gtk_widget_show(xsane_spinbutton);

  /* scan copy fax selection, in hbox of ADF pages */
  if ( (xsane.mode == XSANE_STANDALONE) && (xsane.mode_selection) ) /* display xsane mode selection menu */
  {
    GtkListStore *store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    GtkListStore *simple_model = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);

    GtkTreeIter iter;
    gtk_list_store_append(simple_model, &iter);
    gtk_list_store_set(simple_model, &iter, 0, MENU_ITEM_VIEWER, 1, "", -1);
    gtk_list_store_append(simple_model, &iter);
    gtk_list_store_set(simple_model, &iter, 0, MENU_ITEM_SAVE, 1, "" ,-1);
    gtk_list_store_append(simple_model, &iter);
    gtk_list_store_set(simple_model, &iter, 0, MENU_ITEM_COPY, 1, ""-1);
    gtk_list_store_append(simple_model, &iter);
    gtk_list_store_set(simple_model, &iter, 0, MENU_ITEM_MULTIPAGE, 1, "", -1);
    gtk_list_store_append(simple_model, &iter);
    gtk_list_store_set(simple_model, &iter, 0, MENU_ITEM_FAX, 1, "", -1);

    xsane_modus_add_row(store, XSANE_VIEWER, MENU_ITEM_VIEWER);
    xsane_modus_add_row(store, XSANE_SAVE, MENU_ITEM_SAVE);
    xsane_modus_add_row(store, XSANE_COPY, MENU_ITEM_COPY);
    xsane_modus_add_row(store, XSANE_MULTIPAGE, MENU_ITEM_MULTIPAGE);
    xsane_modus_add_row(store, XSANE_FAX, MENU_ITEM_FAX);

#ifdef XSANE_ACTIVATE_EMAIL
    xsane_modus_add_row(store, XSANE_EMAIL, MENU_ITEM_EMAIL);
    gtk_list_store_append(simple_model, &iter);
    gtk_list_store_set(simple_model, &iter, 0, MENU_ITEM_EMAIL, 1, "", -1);
#endif

    GtkWidget *xsane_modus_combo_box = gtk_combo_box_new_with_model(GTK_TREE_MODEL(store));
    g_object_unref(store);

    {
      GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
      gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(xsane_modus_combo_box), renderer, TRUE);
      gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(xsane_modus_combo_box), renderer, xsane_col_renderer, GINT_TO_POINTER(0), NULL);
    }

    {
      GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
      gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(xsane_modus_combo_box), renderer, TRUE); // Accels will not be aligned if set to false
      gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(xsane_modus_combo_box), renderer, xsane_col_renderer, GINT_TO_POINTER(1), NULL);
      g_object_set(renderer, "xalign", 1.0, NULL); // right-aligned
    }

    GtkWidget *child = gtk_bin_get_child(GTK_BIN(xsane_modus_combo_box));
    gtk_cell_view_set_model(GTK_CELL_VIEW(child), GTK_TREE_MODEL(simple_model));

    xsane_back_gtk_set_tooltip(xsane_modus_combo_box, DESC_XSANE_MODE);

    gtk_box_pack_end(GTK_BOX(hbox), xsane_modus_combo_box, FALSE, FALSE, 5);

    gtk_combo_box_set_active(GTK_COMBO_BOX(xsane_modus_combo_box), xsane.xsane_mode);
    // setting the callback before the previous call results in crash
    g_signal_connect(G_OBJECT(xsane_modus_combo_box), "changed", G_CALLBACK(xsane_modus_callback), NULL);
    gtk_widget_show(xsane_modus_combo_box);

    pixbuf = gdk_pixbuf_new_from_xpm_data(target_xpm);
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_end(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
    g_object_unref(pixbuf);
    gtk_widget_show(pixmapwidget);

    xsane.xsanemode_widget = xsane_modus_combo_box;
  }


  if ( (xsane.xsane_mode == XSANE_SAVE) || (xsane.xsane_mode == XSANE_VIEWER) )
  {
    xsane.copy_number_entry = NULL;

    if ( (xsane.mode == XSANE_STANDALONE) && (!xsane.force_filename) )
    {
      xsane_outputfilename_new(xsane_vbox_xsane_modus); /* create filename box, step and type menu */
    }
  }
  else if (xsane.xsane_mode == XSANE_COPY)
  {
   GtkWidget *xsane_printer_combobox;
   GtkWidget *paper_orientation_combobox;

    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), hbox, FALSE, FALSE, 2);

    pixbuf = gdk_pixbuf_new_from_xpm_data(printer_xpm);
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
    g_object_unref(pixbuf);
    gtk_widget_show(pixmapwidget);


    /* number of copies */
    adjustment = G_OBJECT(gtk_adjustment_new(xsane.copy_number, 1, 99, 1, 10, 0));
    xsane_spinbutton = gtk_spin_button_new(GTK_ADJUSTMENT(adjustment), 0, 0);
    gtk_widget_set_size_request(xsane_spinbutton, 40, -1);
    gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(xsane_spinbutton), FALSE);
    xsane_back_gtk_set_tooltip(xsane_spinbutton, DESC_COPY_NUMBER);
    xsane.copy_number_entry = xsane_spinbutton;
    gtk_box_pack_start(GTK_BOX(hbox), xsane_spinbutton, FALSE, FALSE, 5);
    gtk_widget_show(xsane_spinbutton);


    /* printer position */
    GtkListStore *store = gtk_list_store_new(2, GDK_TYPE_PIXBUF, G_TYPE_INT);
    GtkTreeIter iter;

    for (i = 0; i <= 12; ++i)
    {
     const gchar **xpm_d;

      if (i == 5) /* 5, 6, 7 are not used */
      {
        i = 8;
      }

      switch (i)
      {
        /* portrait */
        default:
        case 0:
           xpm_d = paper_orientation_portrait_top_left_xpm;
         break;

        case 1:
           xpm_d = paper_orientation_portrait_top_right_xpm;
         break;

        case 2:
           xpm_d = paper_orientation_portrait_bottom_right_xpm;
         break;

        case 3:
           xpm_d = paper_orientation_portrait_bottom_left_xpm;
         break;

        case 4:
           xpm_d = paper_orientation_portrait_center_xpm;
         break;

        /* landscape */
        case 8:
           xpm_d = paper_orientation_landscape_top_left_xpm;
         break;

        case 9:
           xpm_d = paper_orientation_landscape_top_right_xpm;
         break;

        case 10:
           xpm_d = paper_orientation_landscape_bottom_right_xpm;
         break;

        case 11:
           xpm_d = paper_orientation_landscape_bottom_left_xpm;
         break;

        case 12:
           xpm_d = paper_orientation_landscape_center_xpm;
         break;
      }
      gtk_list_store_append(store, &iter);
      pixbuf = gdk_pixbuf_new_from_xpm_data(xpm_d);
      gtk_list_store_set(store, &iter, 0, pixbuf, 1, i, -1);
      g_object_unref(pixbuf);
    }

    paper_orientation_combobox = gtk_combo_box_new_with_model(GTK_TREE_MODEL(store));
    g_object_unref(store);

    xsane_back_gtk_set_tooltip(paper_orientation_combobox, DESC_PAPER_ORIENTATION);

    {
      GtkCellRenderer *renderer = gtk_cell_renderer_pixbuf_new();
      gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(paper_orientation_combobox), renderer, TRUE);
      gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(paper_orientation_combobox), renderer, xsane_col_renderer_pixbuf, GINT_TO_POINTER(0), NULL);
    }

    gtk_box_pack_end(GTK_BOX(hbox), paper_orientation_combobox, FALSE, FALSE, 5);

    /* set default selection */
    if (preferences.paper_orientation < 8) /* portrai number is correct */
    {
      gtk_combo_box_set_active(GTK_COMBO_BOX(paper_orientation_combobox), preferences.paper_orientation);
    }
    else /* numbers 5, 6, 7 are unused, so we have to substract 3 for landscape mode */
    {
      gtk_combo_box_set_active(GTK_COMBO_BOX(paper_orientation_combobox), preferences.paper_orientation-3);
    }

    g_signal_connect(G_OBJECT(paper_orientation_combobox), "changed", G_CALLBACK(xsane_paper_orientation_callback), NULL);
    gtk_widget_show(paper_orientation_combobox);

    store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    GtkListStore *simple_model = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);

    for (i=0; i < preferences.printerdefinitions; i++)
    {
      if (i < 12) {
        gchar *accel = gtk_accelerator_get_label((guint) (GDK_KEY_F1+i), GDK_SHIFT_MASK);
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, preferences.printer[i]->name, 1, accel, 2, i, -1);
        g_free(accel);
      } else {
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, preferences.printer[i]->name, 1, "", 2, i, -1);
      }
      gtk_list_store_append(simple_model, &iter);
      gtk_list_store_set(simple_model, &iter, 0, preferences.printer[i]->name, 1, "", -1);

    }

    xsane_printer_combobox = gtk_combo_box_new_with_model(GTK_TREE_MODEL(store));
    g_object_unref(store);

    xsane_back_gtk_set_tooltip(xsane_printer_combobox, DESC_PRINTER_SELECT);

    {
      GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
      gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(xsane_printer_combobox), renderer, TRUE);
      gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(xsane_printer_combobox), renderer, xsane_col_renderer, GINT_TO_POINTER(0), NULL);
    }

    {
      GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
      gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(xsane_printer_combobox), renderer, TRUE); // Accels will not be aligned if set to false
      gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(xsane_printer_combobox), renderer, xsane_col_renderer, GINT_TO_POINTER(1), NULL);
      g_object_set(renderer, "xalign", 1.0, NULL); // right-aligned
    }

    GtkWidget *child = gtk_bin_get_child(GTK_BIN(xsane_printer_combobox));
    gtk_cell_view_set_model(GTK_CELL_VIEW(child), GTK_TREE_MODEL(simple_model));

    gtk_combo_box_set_active(GTK_COMBO_BOX(xsane_printer_combobox), preferences.printernr);
    g_signal_connect(G_OBJECT(xsane_printer_combobox), "changed", G_CALLBACK(xsane_printer_callback), NULL);

    gtk_box_pack_end(GTK_BOX(hbox), xsane_printer_combobox, FALSE, FALSE, 2);
    gtk_widget_show(xsane_printer_combobox);
    gtk_widget_show(hbox);

    xsane.xsaneprinter_widget = xsane_printer_combobox;
  }

#ifdef HAVE_LIBLCMS
    if ((xsane.enable_color_management) && 
	( (xsane.xsane_mode == XSANE_VIEWER) ||
	  (xsane.xsane_mode == XSANE_SAVE) ||
	  (xsane.xsane_mode == XSANE_EMAIL) ||
	  (xsane.xsane_mode == XSANE_MULTIPAGE)
	)
       )
    {
      hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
      gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
      gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), hbox, FALSE, FALSE, 2);
      gtk_widget_show(hbox);
  
      pixbuf = gdk_pixbuf_new_from_xpm_data(cms_xpm);
      pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
      gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
      g_object_unref(pixbuf);
      gtk_widget_show(pixmapwidget);
  
      xsane.cms_function_combobox = xsane_back_gtk_cms_function_combobox_new(preferences.cms_function, G_CALLBACK(xsane_cms_function_combobox_callback));
      gtk_box_pack_end(GTK_BOX(hbox), xsane.cms_function_combobox, TRUE, TRUE, 5);
      gtk_widget_show(xsane.cms_function_combobox);
    }
#endif

  /* input selection */
  const SANE_Option_Descriptor *opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.scansource);
  if (opt)
  {
    if (SANE_OPTION_IS_ACTIVE(opt->cap))
    {
      hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
      gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
      gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), hbox, FALSE, FALSE, 2);

      pixbuf = gdk_pixbuf_new_from_xpm_data(scanner_xpm);
      pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
      gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
      g_object_unref(pixbuf);
      gtk_widget_show(pixmapwidget);

      switch (opt->constraint_type)
      {
        case SANE_CONSTRAINT_STRING_LIST:
        {
         char *set;
         SANE_Status status;

          /* use a "list-selection" widget */
          set = malloc((size_t) opt->size);
          status = xsane_control_option(xsane.dev, xsane.well_known.scansource, SANE_ACTION_GET_VALUE, set, 0);
          if (status == SANE_STATUS_GOOD)
          {
            xsane_combobox_new(hbox, (char **) opt->constraint.string_list, set, opt->constraint_type,
                                  xsane.well_known.scansource, _BGT(opt->desc), 0,
                                  SANE_OPTION_IS_SETTABLE(opt->cap), 0);
          }
          else
          {
            DBG(DBG_error, "scansource_selection: %s %d\n", ERR_FAILED_CONTROL_QUERY, opt->constraint_type);
          }
         }
         break;

        default:
          DBG(DBG_error, "scansource_selection: %s %d\n", ERR_UNKNOWN_CONSTRAINT_TYPE, opt->constraint_type);
      }
      gtk_widget_show(hbox);
    }
  }


  /* scanmode */
  opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.scanmode);
  if (opt)
  {
    if (SANE_OPTION_IS_ACTIVE(opt->cap))
    {
      hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
      gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
      gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), hbox, FALSE, FALSE, 2);

      pixbuf = gdk_pixbuf_new_from_xpm_data(colormode_xpm);
      pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
      gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
      g_object_unref(pixbuf);
      gtk_widget_show(pixmapwidget);

      switch (opt->constraint_type)
      {
        case SANE_CONSTRAINT_STRING_LIST:
        {
          char *set;
          SANE_Status status;

          /* use a "list-selection" widget */
          set = malloc((size_t) opt->size);
          status = xsane_control_option(xsane.dev, xsane.well_known.scanmode, SANE_ACTION_GET_VALUE, set, 0);
          if (status == SANE_STATUS_GOOD)
          {
            xsane_combobox_new(hbox, (char **) opt->constraint.string_list, set, opt->constraint_type,
                                  xsane.well_known.scanmode, _BGT(opt->desc), xsane_scanmode_combobox_callback,
                                  SANE_OPTION_IS_SETTABLE(opt->cap), 0);
          }
          else
          {
            DBG(DBG_error, "scanmode_selection: %s %d\n", ERR_FAILED_CONTROL_QUERY, opt->type);
          }
        }
         break;

         default:
          DBG(DBG_error, "scanmode_selection: %s %d\n", ERR_UNKNOWN_TYPE, opt->type);
      }

      gtk_widget_show(hbox);
    }
  }


  /* show medium selection when not lineart mode and no color management */
  if ((xsane.param.depth != 1) && (!xsane.enable_color_management))
  {
    /* medium selection */
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), hbox, FALSE, FALSE, 2);

    if (xsane.medium_calibration)
    {
      pixbuf = gdk_pixbuf_new_from_xpm_data(medium_edit_xpm);
    }
    else
    {
      pixbuf = gdk_pixbuf_new_from_xpm_data(medium_xpm);
    }
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
    g_object_unref(pixbuf);
    gtk_widget_show(pixmapwidget);

    GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
    GtkTreeIter iter;

    for (i=0; i<preferences.medium_definitions; i++)
    {
      gtk_list_store_append(store, &iter);
      gtk_list_store_set(store, &iter, 0, preferences.medium[i]->name, 1, i, -1);
    }

    xsane_medium_combobox = gtk_combo_box_new_with_model(GTK_TREE_MODEL(store));
    g_object_unref(store);
    xsane_back_gtk_set_tooltip(xsane_medium_combobox, DESC_XSANE_MEDIUM);

    {
      GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
      gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(xsane_medium_combobox), renderer, TRUE);
      gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(xsane_medium_combobox), renderer, xsane_col_renderer, GINT_TO_POINTER(0), NULL);
    }

    gtk_box_pack_end(GTK_BOX(hbox), xsane_medium_combobox, TRUE, TRUE, 5);
    gtk_combo_box_set_active(GTK_COMBO_BOX(xsane_medium_combobox), preferences.medium_nr);
    g_signal_connect(G_OBJECT(xsane_medium_combobox), "changed", G_CALLBACK(xsane_set_medium_callback), NULL);

    gtk_widget_show(xsane_medium_combobox);
    xsane.medium_widget = xsane_medium_combobox;

    gtk_widget_show(hbox);

    if (xsane.medium_calibration) /* are we running in medium calibration mode? */
    {
      xsane_apply_medium_definition_as_enhancement(preferences.medium[preferences.medium_nr]);
      xsane_set_medium(NULL);
    }
    else
    {
      xsane_set_medium(preferences.medium[preferences.medium_nr]);
    }
  }
  else /* no medium selextion for lineart mode: use Full range gamma curve */
  {
    xsane_set_medium(preferences.medium[0]); /* make sure Full range is active */
  }


  if ( (xsane.xsane_mode == XSANE_SAVE) || (xsane.xsane_mode == XSANE_VIEWER) )
  {
    /* resolution selection */
    if (!xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi_x, &xsane.resolution_x, resolution_x_xpm,
                                     DESC_RESOLUTION_X, XSANE_GTK_NAME_X_RESOLUTION)) /* draw x resolution widget if possible */
    {
      xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi_y, &xsane.resolution_y, resolution_y_xpm,
                                  DESC_RESOLUTION_Y, XSANE_GTK_NAME_Y_RESOLUTION); /* ok, also draw y resolution widget */
    }
    else /* no x resolution, so lets draw common resolution widget */
    {
      xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi, &xsane.resolution, resolution_xpm,
                                  DESC_RESOLUTION, XSANE_GTK_NAME_RESOLUTION); 
    }
  }
  else if (xsane.xsane_mode == XSANE_COPY)
  {
    xsane_zoom_widget_new(xsane_vbox_xsane_modus);
  }
  else if (xsane.xsane_mode == XSANE_MULTIPAGE)
  {
    xsane.copy_number_entry = NULL;

    /* resolution selection */
    if (!xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi_x, &xsane.resolution_x, resolution_x_xpm,
                                     DESC_RESOLUTION_X, XSANE_GTK_NAME_X_RESOLUTION)) /* draw x resolution widget if possible */
    {
      xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi_y, &xsane.resolution_y, resolution_y_xpm,
                                  DESC_RESOLUTION_Y, XSANE_GTK_NAME_Y_RESOLUTION); /* ok, also draw y resolution widget */
    }
    else /* no x resolution, so lets draw common resolution widget */
    {
      xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi, &xsane.resolution, resolution_xpm,
                                  DESC_RESOLUTION, XSANE_GTK_NAME_RESOLUTION); 
    }

    xsane_multipage_dialog();
  }
  else if (xsane.xsane_mode == XSANE_FAX)
  {
    xsane.copy_number_entry = NULL;

    xsane.resolution   = 204;
    xsane.resolution_x = 204;
    xsane.resolution_y = 196;
    xsane_set_all_resolutions();

    xsane_fax_dialog();
  }
#ifdef XSANE_ACTIVATE_EMAIL
  else if (xsane.xsane_mode == XSANE_EMAIL)
  {
    xsane.copy_number_entry = NULL;

    /* resolution selection */
    if (!xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi_x, &xsane.resolution_x, resolution_x_xpm,
                                     DESC_RESOLUTION_X, XSANE_GTK_NAME_X_RESOLUTION)) /* draw x resolution widget if possible */
    {
      xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi_y, &xsane.resolution_y, resolution_y_xpm,
                                  DESC_RESOLUTION_Y, XSANE_GTK_NAME_Y_RESOLUTION); /* ok, also draw y resolution widget */
    }
    else /* no x resolution, so lets draw common resolution widget */
    {
      xsane_resolution_widget_new(xsane_vbox_xsane_modus, xsane.well_known.dpi, &xsane.resolution, resolution_xpm,
                                  DESC_RESOLUTION, XSANE_GTK_NAME_RESOLUTION); 
    }

    xsane_email_dialog();
  }
#endif

  /* test if scanner gamma table is selected */

  xsane.scanner_gamma_gray  = FALSE;
  if (xsane.well_known.gamma_vector >0)
  {
    const SANE_Option_Descriptor *gamma_opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.gamma_vector);
    if (SANE_OPTION_IS_ACTIVE(gamma_opt->cap))
    {
      xsane.scanner_gamma_gray  = TRUE;
    }
  }

  xsane.scanner_gamma_color  = FALSE;
  if (xsane.well_known.gamma_vector_r >0)
  {
    const SANE_Option_Descriptor *gamma_opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.gamma_vector_r);
    if (SANE_OPTION_IS_ACTIVE(gamma_opt->cap))
    {
      xsane.scanner_gamma_color  = TRUE;
    }
  }

  /* XSane Frame Enhancement */

  sane_get_parameters(xsane.dev, &xsane.param); /* update xsane.param */

  if (xsane.param.depth == 1)
  {
    switch (xsane.lineart_mode)
    {
      case XSANE_LINEART_STANDARD:
        break;

      case XSANE_LINEART_GRAYSCALE:
      case XSANE_LINEART_XSANE:
        if (xsane.well_known.threshold > 0)
        {
          xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), threshold_xpm, DESC_THRESHOLD,
                                      xsane.threshold_min, xsane.threshold_max, 1.0, 10.0, 0,
                                      &xsane.threshold, &xsane.threshold_widget, 0, xsane_gamma_changed, TRUE);
          xsane_threshold_changed();
        }
        break;

      default:
        break;
    }

    return(xsane_hbox);
  }

  xsane.slider_gray.active   = XSANE_SLIDER_ACTIVE; /* mark slider active */


  if (xsane.enable_color_management) /* do not show gamma widgets when color management is active */
  {
    xsane.gamma            = 1.0;
    xsane.gamma_red        = 1.0;
    xsane.gamma_green      = 1.0;
    xsane.gamma_blue       = 1.0;
    xsane.brightness       = 0.0;
    xsane.brightness_red   = 0.0;
    xsane.brightness_green = 0.0;
    xsane.brightness_blue  = 0.0;
    xsane.contrast         = 0.0;
    xsane.contrast_red     = 0.0;
    xsane.contrast_green   = 0.0;
    xsane.contrast_blue    = 0.0;
    xsane.threshold        = 50.0;

    xsane.slider_gray.value[2]  = 100.0;
    xsane.slider_gray.value[1]  = 50.0;
    xsane.slider_gray.value[0]  = 0.0;
    xsane.slider_red.value[2]   = 100.0;
    xsane.slider_red.value[1]   = 50.0;
    xsane.slider_red.value[0]   = 0.0;
    xsane.slider_green.value[2] = 100.0;
    xsane.slider_green.value[1] = 50.0;
    xsane.slider_green.value[0] = 0.0;
    xsane.slider_blue.value[2]  = 100.0;
    xsane.slider_blue.value[1]  = 50.0;
    xsane.slider_blue.value[0]  = 0.0;

    return(xsane_hbox);
  }


  if ( (xsane.xsane_channels > 1) && (!xsane.enhancement_rgb_default) )
  {
    xsane_separator_new(xsane_vbox_xsane_modus, 2);
  }

  xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), Gamma_xpm, DESC_GAMMA,
                              XSANE_GAMMA_MIN, XSANE_GAMMA_MAX, 0.01, 0.1, 2,
                              &xsane.gamma, &xsane.gamma_widget, 0, xsane_gamma_changed, TRUE);
  if ( (xsane.xsane_channels > 1) && (!xsane.enhancement_rgb_default) )
  {
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), Gamma_red_xpm, DESC_GAMMA_R,
                                XSANE_GAMMA_MIN, XSANE_GAMMA_MAX, 0.01, 0.1, 2,
                                &xsane.gamma_red  , &xsane.gamma_red_widget, 0, xsane_gamma_changed, TRUE);
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), Gamma_green_xpm, DESC_GAMMA_G,
                                XSANE_GAMMA_MIN, XSANE_GAMMA_MAX, 0.01, 0.1, 2,
                                &xsane.gamma_green, &xsane.gamma_green_widget, 0, xsane_gamma_changed, TRUE);
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), Gamma_blue_xpm, DESC_GAMMA_B,
                                XSANE_GAMMA_MIN, XSANE_GAMMA_MAX, 0.01, 0.1, 2,
                                &xsane.gamma_blue , &xsane.gamma_blue_widget, 0, xsane_gamma_changed, TRUE);

    xsane_separator_new(xsane_vbox_xsane_modus, 2);
  }

  xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), brightness_xpm, DESC_BRIGHTNESS,
                              xsane.brightness_min, xsane.brightness_max, 0.1, 1.0, 1,
                              &xsane.brightness, &xsane.brightness_widget, 0, xsane_gamma_changed, TRUE);
  if ( (xsane.xsane_channels > 1) && (!xsane.enhancement_rgb_default) )
  {
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), brightness_red_xpm, DESC_BRIGHTNESS_R,
                                xsane.brightness_min, xsane.brightness_max, 0.1, 1.0, 1,
                                &xsane.brightness_red  , &xsane.brightness_red_widget, 0, xsane_gamma_changed, TRUE);
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), brightness_green_xpm, DESC_BRIGHTNESS_G,
                                xsane.brightness_min, xsane.brightness_max, 0.1, 1.0, 1,
                                &xsane.brightness_green, &xsane.brightness_green_widget, 0, xsane_gamma_changed, TRUE);
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), brightness_blue_xpm, DESC_BRIGHTNESS_B,
                                xsane.brightness_min, xsane.brightness_max, 0.1, 1.0, 1,
                                &xsane.brightness_blue,  &xsane.brightness_blue_widget, 0, xsane_gamma_changed, TRUE);

    xsane_separator_new(xsane_vbox_xsane_modus, 2);
  }

  xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), contrast_xpm, DESC_CONTRAST,
                              xsane.contrast_gray_min, xsane.contrast_max, 0.1, 1.0, 1,
                              &xsane.contrast, &xsane.contrast_widget, 0, xsane_gamma_changed, TRUE);
  if ( (xsane.xsane_channels > 1) && (!xsane.enhancement_rgb_default) )
  {
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), contrast_red_xpm, DESC_CONTRAST_R,
                                xsane.contrast_min, xsane.contrast_max, 0.1, 1.0, 1,
                                &xsane.contrast_red  , &xsane.contrast_red_widget, 0, xsane_gamma_changed, TRUE);
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), contrast_green_xpm, DESC_CONTRAST_G,
                                xsane.contrast_min, xsane.contrast_max, 0.1, 1.0, 1,
                                &xsane.contrast_green, &xsane.contrast_green_widget, 0, xsane_gamma_changed, TRUE);
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(xsane_vbox_xsane_modus), contrast_blue_xpm, DESC_CONTRAST_B,
                                xsane.contrast_min, xsane.contrast_max, 0.1, 1.0, 1,
                                &xsane.contrast_blue,  &xsane.contrast_blue_widget, 0, xsane_gamma_changed, TRUE);
  }


  /* create lower button box (rgb default, negative ,... */
  xsane_hbox_xsane_enhancement = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(xsane_hbox_xsane_enhancement), TRUE);
  gtk_box_pack_start(GTK_BOX(xsane_vbox_xsane_modus), xsane_hbox_xsane_enhancement, FALSE, FALSE, 3);
  gtk_widget_show(xsane_hbox_xsane_enhancement);

  if (xsane.xsane_channels > 1)
  {
    button = xsane_toggle_button_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), xsane_hbox_xsane_enhancement, rgb_default_xpm, DESC_RGB_DEFAULT,
                                                 &xsane.enhancement_rgb_default, xsane_enhancement_rgb_default_callback);
    gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_B, GDK_CONTROL_MASK, DEF_GTK_ACCEL_LOCKED);
  }

  button = xsane_toggle_button_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), xsane_hbox_xsane_enhancement, negative_xpm, DESC_NEGATIVE,
                                               &xsane.negative, xsane_enhancement_negative_callback);
  gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_N, GDK_CONTROL_MASK, DEF_GTK_ACCEL_LOCKED);

  button = xsane_button_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), xsane_hbox_xsane_enhancement, enhance_xpm, DESC_ENH_AUTO,
                                        G_CALLBACK(xsane_auto_enhancement_callback), NULL);
  gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_A, GDK_CONTROL_MASK, DEF_GTK_ACCEL_LOCKED);

  button = xsane_button_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), xsane_hbox_xsane_enhancement, default_enhancement_xpm, DESC_ENH_DEFAULT,
                                        G_CALLBACK(xsane_enhancement_restore_default), NULL);
  gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_0, GDK_CONTROL_MASK, DEF_GTK_ACCEL_LOCKED);


  if (!xsane.medium_calibration) /* do not display "M R" when we are we running in medium calibration mode */
  {
    button = xsane_button_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), xsane_hbox_xsane_enhancement, restore_enhancement_xpm, DESC_ENH_RESTORE,
                                          G_CALLBACK(xsane_enhancement_restore), NULL);
    gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_R, GDK_CONTROL_MASK, DEF_GTK_ACCEL_LOCKED);

    button = xsane_button_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), xsane_hbox_xsane_enhancement, store_enhancement_xpm, DESC_ENH_STORE,
                                          G_CALLBACK(xsane_enhancement_store), NULL);
    gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_plus, GDK_CONTROL_MASK, DEF_GTK_ACCEL_LOCKED);
  }

  xsane_update_histogram(TRUE /* update raw */);
#ifdef HAVE_WORKING_GTK_GAMMACURVE
  xsane_update_gamma_dialog();
#endif

 return(xsane_hbox);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_pref_save(void)
{
 char filename[PATH_MAX];
 int fd;

  DBG(DBG_proc, "xsane_pref_save\n");

  /* first save xsane-specific preferences: */
  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", NULL, NULL, xsane.xsane_rc_set_filename, ".rc", XSANE_PATH_LOCAL_SANE);
/* old version:  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", NULL, "xsane", NULL, ".rc", XSANE_PATH_LOCAL_SANE); */

  DBG(DBG_info2, "saving preferences to \"%s\"\n", filename);

  umask(XSANE_DEFAULT_UMASK); /* define new file permissions */    
  fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0600); /* rw- --- --- */

  if (fd < 0)
  {
   char buf[TEXTBUFSIZE];

    snprintf(buf, sizeof(buf), "%s %s.", ERR_FAILED_CREATE_FILE, strerror(errno));
    xsane_back_gtk_error(buf, TRUE);
    return;
  }
  preferences_save(fd);
  close(fd);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_pref_restore(void)
/* returns true if this is the first time this xsane version is called */
{
 char filename[PATH_MAX];
 int fd;
 int result = TRUE;
 int i;

  DBG(DBG_proc, "xsane_pref_restore\n");

  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", NULL, NULL, xsane.xsane_rc_set_filename, ".rc", XSANE_PATH_LOCAL_SANE);
/* old version:  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", NULL, "xsane", NULL, ".rc", XSANE_PATH_LOCAL_SANE); */
  fd = open(filename, O_RDONLY);

  if (fd >= 0)
  {
    preferences_restore(fd);
    close(fd);

    /* the version test only is done for the local xsane.rc file because each user */
    /* shall accept (or not) the license for xsane */
    if (preferences.xsane_version_str)
    {
      if (!strcmp(preferences.xsane_version_str, XSANE_VERSION))
      {
        result = FALSE; /* this version already has been started */
      }
    }
  }
  else /* no local sane file, look for system file */
  {
    xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", 0, "xsane", 0, ".rc", XSANE_PATH_SYSTEM);
    fd = open(filename, O_RDONLY);

    if (fd >= 0)
    {
      preferences_restore(fd);
      close(fd);
    }
  }

  if (!preferences.preset_area_definitions)
  {
    DBG(DBG_info, "no preset area definitions in preferences file, using predefined list\n");
 
    preferences.preset_area_definitions = sizeof(pref_default_preset_area)/sizeof(pref_default_preset_area_t);
    preferences.preset_area = calloc((size_t) preferences.preset_area_definitions, sizeof(void *));
 
    for (i=0; i<preferences.preset_area_definitions; i++)
    {
      preferences.preset_area[i] = calloc(sizeof(Preferences_preset_area_t), 1);
      preferences.preset_area[i]->name    = strdup(_(pref_default_preset_area[i].name));
      preferences.preset_area[i]->xoffset = pref_default_preset_area[i].xoffset;
      preferences.preset_area[i]->yoffset = pref_default_preset_area[i].yoffset;
      preferences.preset_area[i]->width   = pref_default_preset_area[i].width;
      preferences.preset_area[i]->height  = pref_default_preset_area[i].height;
    }
  }

  if (preferences.xsane_version_str)
  {
    free(preferences.xsane_version_str);
  }
  preferences.xsane_version_str = strdup(XSANE_VERSION); /* store recent xsane-version */

  if (!preferences.tmp_path)
  {
    if (getenv(STRINGIFY(ENVIRONMENT_TEMP_DIR_NAME))) /* if possible get temp path from environment */
    {
      preferences.tmp_path = strdup(getenv(STRINGIFY(ENVIRONMENT_TEMP_DIR_NAME)));
      DBG(DBG_info, "setting temporary directory by environment variable %s: %s\n",
          STRINGIFY(ENVIRONMENT_TEMP_DIR_NAME), preferences.tmp_path);
    }
    else /* otherwise use predefined path */
    {
      preferences.tmp_path = strdup(STRINGIFY(TEMP_PATH));
      DBG(DBG_info, "setting temporary directory to %s\n", preferences.tmp_path);
    }
  }

  if (!preferences.working_directory || (chdir(preferences.working_directory) != 0))
  {
    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof(cwd)))
    {
      preferences.working_directory = strdup(cwd); /* set current working directory */
    }
  }

  if (!preferences.filename)
  {
   char cwd[PATH_MAX];
   char buf[BIGTEXTBUFSIZE]; // size: make C compiler happy

    if (getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)) != NULL)
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)), SLASH, OUT_FILENAME);
      preferences.filename = strdup(buf);
    }
    else if (getcwd(cwd, sizeof(cwd)))
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", cwd, SLASH, OUT_FILENAME);
      preferences.filename = strdup(buf);
    }
    else
    {
      preferences.filename = strdup("");
    }
  }

  if (!preferences.filetype)
  {
    preferences.filetype = strdup(XSANE_FILETYPE_BY_EXT);
  }

  if (preferences.printerdefinitions == 0)
  {
    xsane_new_printer();
  }

  if (!preferences.fax_project)
  {
   char cwd[PATH_MAX];
   char buf[BIGTEXTBUFSIZE]; // size: make C compiler happy

    if (getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)) != NULL)
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)), SLASH, FAXPROJECT);
      preferences.fax_project = strdup(buf);
    }
    else if (getcwd(cwd, sizeof(cwd)))
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", cwd, SLASH, FAXPROJECT);
      preferences.fax_project = strdup(buf);
    }
    else
    {
      preferences.fax_project = strdup("");
    }
  }

  if (!preferences.fax_command)
  {
    preferences.fax_command = strdup(FAXCOMMAND);
  }

  if (!preferences.fax_receiver_option)
  {
    preferences.fax_receiver_option = strdup(FAXRECEIVEROPT);
  }

  if (!preferences.fax_postscript_option)
  {
    preferences.fax_postscript_option = strdup(FAXPOSTSCRIPTOPT);
  }

  if (!preferences.fax_normal_option)
  {
    preferences.fax_normal_option = strdup(FAXNORMALOPT);
  }

  if (!preferences.fax_fine_option)
  {
    preferences.fax_fine_option = strdup(FAXFINEOPT);
  }

  if (!preferences.fax_viewer)
  {
    preferences.fax_viewer = strdup(FAXVIEWER);
  }

#ifdef XSANE_ACTIVATE_EMAIL
  if (!preferences.email_smtp_server)
  {
    preferences.email_smtp_server = strdup("");
  }

  if (!preferences.email_from)
  {
    preferences.email_from = strdup("");
  }

  if (!preferences.email_reply_to)
  {
    preferences.email_reply_to = strdup("");
  }

  if (!preferences.email_pop3_server)
  {
    preferences.email_pop3_server = strdup("");
  }

  if (!preferences.email_auth_user)
  {
    preferences.email_auth_user = strdup("");
  }

  if (!preferences.email_auth_pass)
  {
    preferences.email_auth_pass = strdup("");
  }

  if (!preferences.email_project)
  {
   char cwd[PATH_MAX];
   char buf[BIGTEXTBUFSIZE]; // size: make C compiler happy

    if (getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)) != NULL)
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)), SLASH, EMAILPROJECT);
      preferences.email_project = strdup(buf);
    }
    else if (getcwd(cwd, sizeof(cwd)))
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", cwd, SLASH, EMAILPROJECT);
      preferences.email_project = strdup(buf);
    }
    else
    {
      preferences.email_project = strdup("");
    }
  }

  if (!preferences.email_filetype)
  {
    preferences.email_filetype = strdup(XSANE_DEFAULT_EMAIL_TYPE);
  }
#endif

  if (!preferences.multipage_project)
  {
   char cwd[PATH_MAX];
   char buf[BIGTEXTBUFSIZE];

    if (getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)) != NULL)
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)), SLASH, MULTIPAGEPROJECT);
      preferences.multipage_project = strdup(buf);
    }
    else if (getcwd(cwd, sizeof(cwd)))
    {
      snprintf(buf, sizeof(buf)-2, "%s%c%s", cwd, SLASH, MULTIPAGEPROJECT);
      preferences.multipage_project = strdup(buf);
    }
    else
    {
      preferences.multipage_project = strdup("");
    }
  }

  if (!preferences.multipage_filetype)
  {
    preferences.multipage_filetype = strdup(MULTIPAGEFILETYPE);
  }

  if (!preferences.ocr_command)
  {
    preferences.ocr_command = strdup(OCRCOMMAND);
  }

  if (!preferences.ocr_inputfile_option)
  {
    preferences.ocr_inputfile_option = strdup(OCRINPUTFILEOPT);
  }

  if (!preferences.ocr_outputfile_option)
  {
    preferences.ocr_outputfile_option = strdup(OCROUTPUTFILEOPT);
  }

  if (!preferences.ocr_gui_outfd_option)
  {
    preferences.ocr_gui_outfd_option = strdup(OCROUTFDOPT);
  }

  if (!preferences.ocr_progress_keyword)
  {
    preferences.ocr_progress_keyword = strdup(OCRPROGRESSKEY);
  }

  if (!preferences.browser)
  {
    if (getenv(STRINGIFY(ENVIRONMENT_BROWSER_NAME)))
    {
      preferences.browser = strdup(getenv(STRINGIFY(ENVIRONMENT_BROWSER_NAME)));
    }
    else
    {
      preferences.browser = strdup(DEFAULT_BROWSER);
    }
  }

  if (xsane.mode != XSANE_GIMP_EXTENSION)
  {
    if (xsane.xsane_mode < 0)
    {
      xsane.xsane_mode = preferences.xsane_mode;
    }
  }

 return result;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_pref_save_media(void)
{
 char filename[PATH_MAX];
 int fd;

  DBG(DBG_proc, "xsane_pref_save_media\n");

  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", NULL, "xsane", NULL, ".mdf", XSANE_PATH_LOCAL_SANE);

  DBG(DBG_info2, "saving media to \"%s\"\n", filename);

  umask(XSANE_DEFAULT_UMASK); /* define new file permissions */    
  fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0600); /* rw- --- --- */

  if (fd < 0)
  {
   char buf[TEXTBUFSIZE];

    snprintf(buf, sizeof(buf), "%s %s.", ERR_FAILED_CREATE_FILE, strerror(errno));
    xsane_back_gtk_error(buf, TRUE);
    return;
  }
  preferences_save_media(fd);
  close(fd);
}
/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_pref_restore_media(void)
{
 char filename[PATH_MAX];
 int fd;

  DBG(DBG_proc, "xsane_pref_restore_media\n");

  preferences.medium_definitions = 0;

  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", NULL, "xsane", NULL, ".mdf", XSANE_PATH_LOCAL_SANE);
  fd = open(filename, O_RDONLY);

  if (fd >= 0)
  {
    preferences_restore_media(fd);
    close(fd);
  }

  if (!preferences.medium_definitions)
  {
    DBG(DBG_info, "no medium definitions found, using predefined list\n");
 
    preferences.medium_definitions = sizeof(pref_default_medium)/sizeof(Preferences_medium_t);
    preferences.medium = calloc((size_t) preferences.medium_definitions, sizeof(void *));
 
    for (int i=0; i<preferences.medium_definitions; i++)
    {
      preferences.medium[i] = calloc(sizeof(Preferences_medium_t), 1);
      preferences.medium[i]->name            = strdup(_(pref_default_medium[i].name));
      preferences.medium[i]->shadow_gray     = pref_default_medium[i].shadow_gray;
      preferences.medium[i]->shadow_red      = pref_default_medium[i].shadow_red;
      preferences.medium[i]->shadow_green    = pref_default_medium[i].shadow_green;
      preferences.medium[i]->shadow_blue     = pref_default_medium[i].shadow_blue;
      preferences.medium[i]->highlight_gray  = pref_default_medium[i].highlight_gray;
      preferences.medium[i]->highlight_red   = pref_default_medium[i].highlight_red;
      preferences.medium[i]->highlight_green = pref_default_medium[i].highlight_green;
      preferences.medium[i]->highlight_blue  = pref_default_medium[i].highlight_blue;
      preferences.medium[i]->gamma_gray      = pref_default_medium[i].gamma_gray;
      preferences.medium[i]->gamma_red       = pref_default_medium[i].gamma_red;
      preferences.medium[i]->gamma_green     = pref_default_medium[i].gamma_green;
      preferences.medium[i]->gamma_blue      = pref_default_medium[i].gamma_blue;
      preferences.medium[i]->negative        = pref_default_medium[i].negative;
    }
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static RETSIGTYPE xsane_quit_handler(int signal)
{
  DBG(DBG_proc, "xsane_quit_handler\n");

  xsane_quit();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static RETSIGTYPE xsane_sigchld_handler(int signal)
{
 int status;
 XsaneChildprocess **childprocess_listptr = &xsane.childprocess_list;
 XsaneChildprocess *childprocess = xsane.childprocess_list;

  DBG(DBG_proc, "xsane_sigchld_handler\n");

  /* normally we would do a wait(&status); here, but some backends fork() a reader
     process and test the return status of waitpid() that returns with an error
     when we get the signal at first and clean up the process with wait().
     A backend should not handle this as error but some do and so we have to handle this */

  while (childprocess)
  {
   XsaneChildprocess *nextprocess;
   pid_t pid;

    pid = waitpid(childprocess->pid, &status, WNOHANG);
    if ( (WIFEXITED(status)) && (pid == childprocess->pid) )
    {
      DBG(DBG_info, "deleting pid %d from list\n", childprocess->pid);

      nextprocess = childprocess->next;
      free(childprocess); /* free memory of element */
      childprocess = nextprocess; /* go to next element */
      *childprocess_listptr = childprocess; /* remove element from list */
      /* childprocess_listptr keeps the same !!! */
    }
    else
    {
      DBG(DBG_info, "keeping pid %d in list\n", childprocess->pid);

      childprocess_listptr = &childprocess->next; /* set pointer to next element */
      childprocess = childprocess->next; /* go to next element */
    }
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_quit(void)
{
  DBG(DBG_proc, "xsane_quit\n");

  while (xsane.viewer_list) /* remove all viewer images */
  {
   Viewer *next_viewer = xsane.viewer_list->next_viewer; /* store pointer to next viewer */

    DBG(DBG_info, "removing viewer image %s\n", xsane.viewer_list->filename);
    remove(xsane.viewer_list->filename); /* remove image file */

    gtk_widget_destroy(xsane.viewer_list->top); /* destroy the viewer window */
    free(xsane.viewer_list); /* free memory of struct Viewer */

    xsane.viewer_list = next_viewer;
  }

  if (xsane.preview)
  {
    Preview *preview = xsane.preview;
    xsane.preview = 0;
    preview_destroy(preview);
  }

#ifdef XSANE_ACTIVATE_EMAIL
  if (xsane.email_project_save)
  {
    xsane.email_project_save = 0;
    xsane_email_project_save();
  }
#endif

  while (xsane.back_gtk_message_dialog_active)
  {
    gtk_main_iteration();
  }

  if (xsane.dev)
  {
    sane_close(xsane.dev);
  }

  sane_exit();
  gtk_main_quit();

  if (xsane.preview_gamma_data_red)
  {
    free(xsane.preview_gamma_data_red);
    free(xsane.preview_gamma_data_green);
    free(xsane.preview_gamma_data_blue);

    xsane.preview_gamma_data_red   = 0;
    xsane.preview_gamma_data_green = 0;
    xsane.preview_gamma_data_blue  = 0;
  }

#ifdef HAVE_ANY_GIMP
  if (xsane.mode == XSANE_GIMP_EXTENSION)
  {
    gegl_exit();
    gimp_quit();
  }
#endif

  if (preferences.printer)
  {
    free(preferences.printer);
  }

  exit(0);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_exit(void) /* this is called when xsane exits before gtk_main is called */
{
  DBG(DBG_proc, "xsane_exit\n");

  while (xsane.back_gtk_message_dialog_active)
  {
    DBG(DBG_info, "calling gtk_main_iteration\n");
    gtk_main_iteration();
  }

  sane_exit();

#ifdef HAVE_ANY_GIMP
  if (xsane.mode == XSANE_GIMP_EXTENSION)
  {
    gegl_exit();
    gimp_quit();
  }
#endif
  exit(0);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_standard_option_win_delete(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_standard_option_win_delete\n");

  if (preferences.show_standard_options)
  {
    xsane_window_get_position(xsane.standard_options_dialog, &xsane.standard_options_dialog_posx, &xsane.standard_options_dialog_posy);
    gtk_window_move(GTK_WINDOW(xsane.standard_options_dialog), xsane.standard_options_dialog_posx, xsane.standard_options_dialog_posy);
  }

  gtk_widget_hide(widget);
  preferences.show_standard_options = FALSE;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_standard_options_widget), preferences.show_standard_options);
  return TRUE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_advanced_option_win_delete(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_advanced_option_win_delete\n");

  if (preferences.show_advanced_options)
  {
    xsane_window_get_position(xsane.advanced_options_dialog, &xsane.advanced_options_dialog_posx, &xsane.advanced_options_dialog_posy);
    gtk_window_move(GTK_WINDOW(xsane.advanced_options_dialog), xsane.advanced_options_dialog_posx, xsane.advanced_options_dialog_posy);
  }

  gtk_widget_hide(widget);
  preferences.show_advanced_options = FALSE;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_advanced_options_widget), preferences.show_advanced_options);
  return TRUE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

/* Invoked when window manager's "delete" (or "close") function is invoked.  */
static gint xsane_scan_win_delete(GtkWidget *w, gpointer data)
{
 int unsaved_images = 0;
 Viewer *viewer = xsane.viewer_list;

  DBG(DBG_proc, "xsane_scan_win_delete\n");

  xsane_scan_done(-1); /* stop scanner when still scanning */

  while (viewer)
  {
    if (!viewer->image_saved)
    {
      unsaved_images++;
    }
    viewer = viewer->next_viewer;
  }

  if (unsaved_images)
  {
   char buf[TEXTBUFSIZE];

    snprintf(buf, sizeof(buf), WARN_UNSAVED_IMAGES, unsaved_images);
    if (xsane_back_gtk_decision(ERR_HEADER_WARNING, warning_xpm, buf, BUTTON_DO_NOT_CLOSE, BUTTON_DISCARD_ALL_IMAGES, TRUE /* wait */))
    {
      return TRUE;
    }
  }

  xsane_pref_save();
  xsane_pref_save_media();

  if (preferences.save_devprefs_at_exit)
  {
    xsane_device_preferences_store();
  }

  xsane_quit();
  return FALSE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_preview_window_destroyed(GtkWidget *widget, gpointer call_data)
{
  DBG(DBG_proc, "xsane_preview_window_destroyed\n");

  gtk_widget_hide(widget);
  xsane.show_preview = FALSE;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_preview_widget), FALSE);
  return TRUE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_preview_callback(GtkWidget * widget, gpointer call_data)
{
  DBG(DBG_proc, "xsane_show_preview_callback\n");

  if (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)))
  {
    gtk_widget_show(xsane.preview->top);
    xsane.show_preview = TRUE;
  }
  else
  {
    gtk_widget_hide(xsane.preview->top);
    xsane.show_preview = FALSE;
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_files_build_menu(void)
{
 GtkWidget *menu, *item;

  DBG(DBG_proc, "xsane_files_build_menu\n");

  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);

  /* XSane info dialog */

  item = gtk_menu_item_new_with_label(MENU_ITEM_INFO);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_info_dialog), NULL);
  gtk_widget_show(item);

  
  /* Quit */

  item = gtk_menu_item_new_with_label(MENU_ITEM_QUIT);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_Q, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_signal_connect(G_OBJECT(item), "activate",  G_CALLBACK(xsane_scan_win_delete), NULL);
  gtk_widget_show(item);

  return menu;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_medium_move_up_callback(GtkWidget *widget, gpointer user_data)
{
  
  DBG(DBG_proc, "xsane_medium_move_up_callback\n");

  int selection = GPOINTER_TO_INT(user_data);

  if (selection > 1) /* make sure "full range" stays at top */
  {
   Preferences_medium_t *help_medium;

    gtk_combo_box_popdown(GTK_COMBO_BOX(xsane.medium_widget));
   
    DBG(DBG_info ,"moving up %s\n", preferences.medium[selection]->name);
  
    help_medium = preferences.medium[selection-1];
    preferences.medium[selection-1] = preferences.medium[selection];
    preferences.medium[selection] = help_medium;
    
    if (preferences.medium_nr == selection)
    {
      preferences.medium_nr--;
    }
    else if (preferences.medium_nr == selection-1)
    {
      preferences.medium_nr++;
    }
  
    xsane_back_gtk_refresh_dialog(); /* brute-force: update menu */
  }

  return TRUE; /* event is handled */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_medium_move_down_callback(GtkWidget *widget, gpointer user_data)
{
  DBG(DBG_proc, "xsane_medium_move_down_callback\n");
  
  int selection = GPOINTER_TO_INT(user_data);

  if ((selection) && (selection < preferences.medium_definitions-1))
  {
   Preferences_medium_t *help_medium;

    gtk_combo_box_popdown(GTK_COMBO_BOX(xsane.medium_widget));
   
    DBG(DBG_info ,"moving down %s\n", preferences.medium[selection]->name);
  
    help_medium = preferences.medium[selection];
    preferences.medium[selection] = preferences.medium[selection+1];
    preferences.medium[selection+1] = help_medium;
    
    if (preferences.medium_nr == selection)
    {
      preferences.medium_nr++;
    }
    else if (preferences.medium_nr == selection+1)
    {
      preferences.medium_nr--;
    }
  
    xsane_back_gtk_refresh_dialog(); /* brute-force: update menu */
  }

  return TRUE; /* event is handled */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_medium_rename_callback(GtkWidget *widget, gpointer user_data)
{
 char *oldname;
 char *newname;

  DBG(DBG_proc, "xsane_medium_rename_callback\n");

  int selection = GPOINTER_TO_INT(user_data);

  oldname = strdup(preferences.medium[selection]->name);

  DBG(DBG_info ,"rename %s\n", oldname);

  gtk_combo_box_popdown(GTK_COMBO_BOX(xsane.medium_widget));

  if (!xsane_front_gtk_getname_dialog(WINDOW_MEDIUM_RENAME, DESC_MEDIUM_RENAME, oldname, &newname))
  {
    free(preferences.medium[selection]->name);
    preferences.medium[selection]->name = strdup(newname);
    DBG(DBG_info, "renaming %s to %s\n", oldname, newname);

    xsane_back_gtk_refresh_dialog(); /* update menu */
  }

  free(oldname);
  free(newname);

  xsane_set_sensitivity(TRUE);

  return TRUE; /* event is handled */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_medium_add_callback(GtkWidget *widget, gpointer user_data)
{
 char *oldname;
 char *newname;

  DBG(DBG_proc, "xsane_medium_add_callback\n");

  /* add new item after selected item */
  int selection = GPOINTER_TO_INT(user_data) + 1;

  oldname = strdup(TEXT_NEW_MEDIA_NAME);

  gtk_combo_box_popdown(GTK_COMBO_BOX(xsane.medium_widget));

  if (!xsane_front_gtk_getname_dialog(WINDOW_MEDIUM_ADD, DESC_MEDIUM_ADD, oldname, &newname))
  {
    preferences.medium_definitions++;
    preferences.medium = realloc(preferences.medium, (size_t) preferences.medium_definitions * sizeof(void *));

    for (int i = preferences.medium_definitions-1; i > selection; i--)
    {
      preferences.medium[i] = preferences.medium[i-1];
    }

    DBG(DBG_info, "adding new media %s\n", newname);

    if (xsane.negative)
    {
      preferences.medium[selection] = calloc(sizeof(Preferences_medium_t), 1);
      preferences.medium[selection]->name            = strdup(newname);
      preferences.medium[selection]->shadow_gray     = 100.0 - xsane.slider_gray.value[2];
      preferences.medium[selection]->shadow_red      = 100.0 - xsane.slider_red.value[2];
      preferences.medium[selection]->shadow_green    = 100.0 - xsane.slider_green.value[2];
      preferences.medium[selection]->shadow_blue     = 100.0 - xsane.slider_blue.value[2];
      preferences.medium[selection]->highlight_gray  = 100.0 - xsane.slider_gray.value[0];
      preferences.medium[selection]->highlight_red   = 100.0 - xsane.slider_red.value[0];
      preferences.medium[selection]->highlight_green = 100.0 - xsane.slider_green.value[0];
      preferences.medium[selection]->highlight_blue  = 100.0 - xsane.slider_blue.value[0];
      preferences.medium[selection]->gamma_gray      = xsane.gamma;
      preferences.medium[selection]->gamma_red       = xsane.gamma * xsane.gamma_red;
      preferences.medium[selection]->gamma_green     = xsane.gamma * xsane.gamma_green;
      preferences.medium[selection]->gamma_blue      = xsane.gamma * xsane.gamma_blue;
      preferences.medium[selection]->negative        = xsane.negative;
    }
    else
    { 
      preferences.medium[selection] = calloc(sizeof(Preferences_medium_t), 1);
      preferences.medium[selection]->name            = strdup(newname);
      preferences.medium[selection]->shadow_gray     = xsane.slider_gray.value[0];
      preferences.medium[selection]->shadow_red      = xsane.slider_red.value[0];
      preferences.medium[selection]->shadow_green    = xsane.slider_green.value[0];
      preferences.medium[selection]->shadow_blue     = xsane.slider_blue.value[0];
      preferences.medium[selection]->highlight_gray  = xsane.slider_gray.value[2];
      preferences.medium[selection]->highlight_red   = xsane.slider_red.value[2];
      preferences.medium[selection]->highlight_green = xsane.slider_green.value[2];
      preferences.medium[selection]->highlight_blue  = xsane.slider_blue.value[2];
      preferences.medium[selection]->gamma_gray      = xsane.gamma;
      preferences.medium[selection]->gamma_red       = xsane.gamma * xsane.gamma_red;
      preferences.medium[selection]->gamma_green     = xsane.gamma * xsane.gamma_green;
      preferences.medium[selection]->gamma_blue      = xsane.gamma * xsane.gamma_blue;
      preferences.medium[selection]->negative        = xsane.negative;
    }

    preferences.medium_nr = selection; /* activate new created medium */

    xsane_back_gtk_refresh_dialog(); /* update menu */
    xsane_enhancement_by_gamma(); /* update sliders */
  }

  free(oldname);
  free(newname);

  xsane_set_sensitivity(TRUE);

  return TRUE; /* event is handled */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_medium_delete_callback(GtkWidget *widget, gpointer user_data)
{
  DBG(DBG_proc, "xsane_medium_delete_callback\n");

  int selection = GPOINTER_TO_INT(user_data);

  if (selection) /* full range can not be deleted */
  {
    DBG(DBG_info ,"deleting %s\n", preferences.medium[selection]->name);

    gtk_combo_box_popdown(GTK_COMBO_BOX(xsane.medium_widget));
  //  free(preferences.medium[selection]);

    preferences.medium_definitions--;

    for (int i = selection; i < preferences.medium_definitions; i++)
    {
      preferences.medium[i] = preferences.medium[i+1];
    }
    preferences.medium = realloc(preferences.medium, (size_t) preferences.medium_definitions * sizeof(void *)); // NEW

    if (preferences.medium_nr == selection)
    {
      preferences.medium_nr--;
      xsane.medium_changed = TRUE;

      if (xsane.medium_calibration) /* are we running in medium calibration mode? */
      {
        xsane_apply_medium_definition_as_enhancement(preferences.medium[preferences.medium_nr]);
        xsane_set_medium(NULL);
      }
      else
      {
        xsane_set_medium(preferences.medium[preferences.medium_nr]);
      }

      xsane_enhancement_by_gamma(); /* update sliders */
    }

    xsane_back_gtk_refresh_dialog(); /* update menu */

    xsane_update_gamma_curve(TRUE); /* if necessary update preview gamma */

    preview_display_valid(xsane.preview); /* update valid status of preview image */
    /* the valid status depends on gamma handling an medium change */
  }

  return TRUE; /* event is handled */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gboolean xsane_popup_open = FALSE;

static void xsane_popup_deactivate_callback(void) {
 xsane_popup_open = FALSE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_medium_context_menu_callback(GdkEvent *event)
{
  DBG(DBG_proc, "xsane_medium_context_menu_callback\n");

  if (event->type == GDK_BUTTON_PRESS)
  {
    const GdkEventButton *event_button = (GdkEventButton *) event;

    if (event_button->button == 3)
    {

      if ((!xsane_popup_open) && (xsane.medium_widget) && (xsane.param.depth != 1) && (!xsane.enable_color_management))
      {
        GValue value=G_VALUE_INIT;

        g_object_get_property(G_OBJECT(xsane.medium_widget), "popup-shown", &value);
        const gboolean is_shown = g_value_get_boolean(&value);
        g_value_unset(&value);

        if (is_shown) {
          GtkWidget *widget = gtk_get_event_widget(event);

          if (widget && GTK_IS_MENU_ITEM(widget)) {
            GtkWidget *child = gtk_bin_get_child (GTK_BIN (widget));

            if (child && GTK_IS_CELL_VIEW(child))
            {
              GtkTreePath *path = gtk_cell_view_get_displayed_row(GTK_CELL_VIEW(child));
              GtkTreeModel *model = gtk_cell_view_get_model(GTK_CELL_VIEW(child));
              GtkTreeIter iter;
              if (gtk_tree_model_get_iter(model, &iter, path))
              {
                gtk_tree_model_get_value(model, &iter, 1, &value);
                const int selection = g_value_get_int(&value);

                char buf[TEXTBUFSIZE];

                GtkWidget *menu = gtk_menu_new();
                GtkWidget *menu_item;
                if (xsane.medium_calibration) /* are we running in medium calibration mode? */
                {
                  /* add medium */
                  menu_item = gtk_menu_item_new_with_label(MENU_ITEM_MEDIUM_ADD);
                  gtk_widget_show(menu_item);
                  gtk_container_add(GTK_CONTAINER(menu), menu_item);
                  g_signal_connect(G_OBJECT(menu_item), "activate", G_CALLBACK(xsane_medium_add_callback), GINT_TO_POINTER(selection));
                }
                                                                                                
                /* rename medium */
                snprintf(buf, sizeof(buf), "%s: %s", preferences.medium[selection]->name, MENU_ITEM_RENAME);
                menu_item = gtk_menu_item_new_with_label(buf);
                gtk_widget_show(menu_item);
                gtk_container_add(GTK_CONTAINER(menu), menu_item);
                g_signal_connect(G_OBJECT(menu_item), "activate", G_CALLBACK(xsane_medium_rename_callback), GINT_TO_POINTER(selection));
                                                                                                
                if (selection) /* not available for "full area" */
                {
                  /* delete medium */
                  snprintf(buf, sizeof(buf), "%s: %s", preferences.medium[selection]->name, MENU_ITEM_DELETE);
                  menu_item = gtk_menu_item_new_with_label(buf);
                  gtk_widget_show(menu_item);
                  gtk_container_add(GTK_CONTAINER(menu), menu_item);
                  g_signal_connect(G_OBJECT(menu_item), "activate", G_CALLBACK(xsane_medium_delete_callback), GINT_TO_POINTER(selection));
                }
                                                                                                
                if (selection>1) /* available from 3rd item */
                {
                  /* move up */
                  snprintf(buf, sizeof(buf), "%s: %s", preferences.medium[selection]->name, MENU_ITEM_MOVE_UP);
                  menu_item = gtk_menu_item_new_with_label(buf);
                  gtk_widget_show(menu_item);
                  gtk_container_add(GTK_CONTAINER(menu), menu_item);
                  g_signal_connect(G_OBJECT(menu_item), "activate", G_CALLBACK(xsane_medium_move_up_callback), GINT_TO_POINTER(selection));
                }
                                                                                                
                if ((selection) && (selection < preferences.medium_definitions-1))
                {
                  /* move down */
                  snprintf(buf, sizeof(buf), "%s: %s", preferences.medium[selection]->name, MENU_ITEM_MOVE_DWN);
                  menu_item = gtk_menu_item_new_with_label(buf);
                  gtk_widget_show(menu_item);
                  gtk_container_add(GTK_CONTAINER(menu), menu_item);
                  g_signal_connect(G_OBJECT(menu_item), "activate", G_CALLBACK(xsane_medium_move_down_callback), GINT_TO_POINTER(selection));
                }
                g_signal_connect(G_OBJECT(menu), "deactivate", G_CALLBACK(xsane_popup_deactivate_callback), NULL);
                gtk_menu_popup(GTK_MENU(menu), NULL, NULL, NULL, NULL, event_button->button, event_button->time);
                xsane_popup_open = TRUE;
                return TRUE; /* event is handled */
              }
            }
          }
        }
      }
    }
  }
 return FALSE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gboolean xsane_medium_rebuild_func(gpointer user_data)
{
  xsane_enhancement_by_gamma(); /* update sliders */
  xsane_back_gtk_refresh_dialog(); /* update menu */

  xsane_update_gamma_curve(TRUE); /* if necessary update preview gamma */

  preview_display_valid(xsane.preview); /* update valid status of preview image */
  /* the valid status depends on gamma handling an medium change */

  return FALSE; // remove as event
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_set_medium_callback(GtkWidget *widget, gpointer data)
{
  GValue value=G_VALUE_INIT;

  DBG(DBG_proc, "xsane_set_medium_callback\n");

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 1, &value);

  int medium_nr = g_value_get_int(&value);

  g_value_unset(&value);

  if (medium_nr != preferences.medium_nr)
  {
    xsane.medium_changed = TRUE;
  }

  preferences.medium_nr = medium_nr;

  if (xsane.medium_calibration) /* are we running in medium calibration mode? */
  {
    xsane_apply_medium_definition_as_enhancement(preferences.medium[preferences.medium_nr]);
    xsane_set_medium(NULL);
  }
  else
  {
    xsane_set_medium(preferences.medium[preferences.medium_nr]);
  }
  g_idle_add(xsane_medium_rebuild_func, NULL);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_set_pref_unit_callback(GtkWidget *widget, gpointer data)
{
 const char *unit = data;
 double unit_conversion_factor = 1.0;

  DBG(DBG_proc, "xsane_set_pref_unit_callback\n");

  g_signal_handlers_block_by_func(G_OBJECT(xsane.length_unit_mm), G_CALLBACK(xsane_set_pref_unit_callback), "mm");
  g_signal_handlers_block_by_func(G_OBJECT(xsane.length_unit_cm), G_CALLBACK(xsane_set_pref_unit_callback), "cm");
  g_signal_handlers_block_by_func(G_OBJECT(xsane.length_unit_in), G_CALLBACK(xsane_set_pref_unit_callback), "in");

  if (strcmp(unit, "mm") == 0)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_mm), TRUE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_cm), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_in), FALSE);
  }
  else if (strcmp(unit, "cm") == 0)
  {
    unit_conversion_factor = 10.0;
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_mm), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_cm), TRUE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_in), FALSE);
  }
  else if (strcmp(unit, "in") == 0)
  {
    unit_conversion_factor = 25.4;
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_mm), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_cm), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.length_unit_in), TRUE);
  }

  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.length_unit_mm), G_CALLBACK(xsane_set_pref_unit_callback), "mm");
  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.length_unit_cm), G_CALLBACK(xsane_set_pref_unit_callback), "cm");
  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.length_unit_in), G_CALLBACK(xsane_set_pref_unit_callback), "in");

  preferences.length_unit = unit_conversion_factor;

  xsane_refresh_dialog();

  if (xsane.preview)
  {
    preview_redraw_rulers(xsane.preview); /* redraw rulers */
  }

  xsane_batch_scan_update_label_list(); /* update units in batch scan list */

  xsane_pref_save();
}

/* ---------------------------------------------------------------------------------------------------------------------- */
#ifdef HAVE_LIBLCMS
static void xsane_enable_color_management_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_enable_color_management_callback\n");

  xsane.enable_color_management = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)));

  gtk_widget_set_sensitive(xsane.edit_medium_definition_widget, (xsane.enable_color_management) == 0);

  if (xsane.enable_color_management)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.edit_medium_definition_widget), FALSE);
    xsane.medium_calibration = FALSE;
  }

  xsane.gamma            = 1.0;
  xsane.gamma_red        = 1.0;
  xsane.gamma_green      = 1.0;
  xsane.gamma_blue       = 1.0;
  xsane.brightness       = 0.0;
  xsane.brightness_red   = 0.0;
  xsane.brightness_green = 0.0;
  xsane.brightness_blue  = 0.0;
  xsane.contrast         = 0.0;
  xsane.contrast_red     = 0.0;
  xsane.contrast_green   = 0.0;
  xsane.contrast_blue    = 0.0;
  xsane.threshold        = 50.0;

  xsane.slider_gray.value[2]  = 100.0;
  xsane.slider_gray.value[1]  = 50.0;
  xsane.slider_gray.value[0]  = 0.0;
  xsane.slider_red.value[2]   = 100.0;
  xsane.slider_red.value[1]   = 50.0;
  xsane.slider_red.value[0]   = 0.0;
  xsane.slider_green.value[2] = 100.0;
  xsane.slider_green.value[1] = 50.0;
  xsane.slider_green.value[0] = 0.0;
  xsane.slider_blue.value[2]  = 100.0;
  xsane.slider_blue.value[1]  = 50.0;
  xsane.slider_blue.value[0]  = 0.0;

  xsane_update_sliders();
  xsane_update_gamma_curve(FALSE);
  xsane_batch_scan_update_icon_list();
  xsane_refresh_dialog();
}
#endif
/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_edit_medium_definition_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_edit_medium_definition_callback\n");

  if (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget))) /* enable edit mode */
  {
    DBG(DBG_info2, "enabling edit mode\n");

    xsane.medium_calibration = TRUE;
    xsane.no_preview_medium_gamma = TRUE;

    xsane.brightness_min    = XSANE_MEDIUM_CALIB_BRIGHTNESS_MIN;
    xsane.brightness_max    = XSANE_MEDIUM_CALIB_BRIGHTNESS_MAX;
    xsane.contrast_gray_min = XSANE_CONTRAST_GRAY_MIN;
    xsane.contrast_min      = XSANE_MEDIUM_CALIB_CONTRAST_MIN;
    xsane.contrast_max      = XSANE_MEDIUM_CALIB_CONTRAST_MAX;

    xsane_apply_medium_definition_as_enhancement(preferences.medium[preferences.medium_nr]);
    xsane_set_medium(NULL);
  }
  else  /* disable edit mode */
  {
    DBG(DBG_info2, "disabling edit mode\n");

    xsane.medium_calibration = FALSE;
    xsane.no_preview_medium_gamma = FALSE;

    xsane.brightness_min    = XSANE_BRIGHTNESS_MIN;
    xsane.brightness_max    = XSANE_BRIGHTNESS_MAX;
    xsane.contrast_gray_min = XSANE_CONTRAST_GRAY_MIN;
    xsane.contrast_min      = XSANE_CONTRAST_MIN;
    xsane.contrast_max      = XSANE_CONTRAST_MAX;

    xsane_apply_medium_definition_as_enhancement(preferences.medium[0]);
    xsane_set_medium(preferences.medium[preferences.medium_nr]);
  }

  xsane_enhancement_by_gamma(); /* update sliders */
  xsane_back_gtk_refresh_dialog(); /* update dialog */

  xsane_update_gamma_curve(TRUE); /* if necessary update preview gamma */
}
#if 0 // not available in gtk3
/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_set_update_policy_callback(GtkWidget *widget, gpointer data)
{
 GtkUpdateType policy = (GtkUpdateType) data;

  DBG(DBG_proc, "xsane_set_update_policy_callback\n");

  g_signal_handlers_block_by_func(G_OBJECT(xsane.update_policy_continu), G_CALLBACK(xsane_set_update_policy_callback),
                                   (void *) GTK_UPDATE_CONTINUOUS);
  g_signal_handlers_block_by_func(G_OBJECT(xsane.update_policy_discont), G_CALLBACK(xsane_set_update_policy_callback),
                                   (void *) GTK_UPDATE_DISCONTINUOUS);
  g_signal_handlers_block_by_func(G_OBJECT(xsane.update_policy_delayed), G_CALLBACK(xsane_set_update_policy_callback),
                                   (void *) GTK_UPDATE_DELAYED);

  if (policy == GTK_UPDATE_CONTINUOUS)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_continu), TRUE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_discont), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_delayed), FALSE);
  }
  else if (policy == GTK_UPDATE_DISCONTINUOUS)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_continu), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_discont), TRUE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_delayed), FALSE);
  }
  else if (policy == GTK_UPDATE_DELAYED)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_continu), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_discont), FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.update_policy_delayed), TRUE);
  }

  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.update_policy_continu), G_CALLBACK(xsane_set_update_policy_callback),
                                     (void *) GTK_UPDATE_CONTINUOUS);
  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.update_policy_discont), G_CALLBACK(xsane_set_update_policy_callback),
                                     (void *) GTK_UPDATE_DISCONTINUOUS);
  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.update_policy_delayed), G_CALLBACK(xsane_set_update_policy_callback),
                                     (void *) GTK_UPDATE_DELAYED);

  preferences.gtk_update_policy = policy;
  xsane_pref_save();

  xsane_back_gtk_refresh_dialog();
}
#endif
/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_close_info_callback(GtkWidget *widget, gpointer data)
{
 GtkWidget *dialog_widget = data;

  DBG(DBG_proc, "xsane_close_info_callback\n");

  gtk_widget_destroy(dialog_widget);

  xsane_set_sensitivity(TRUE);

 return FALSE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_info_dialog(GtkWidget *widget, gpointer data)
{
 GtkWidget *info_dialog, *vbox, *button, *frame, *framebox, *hbox, *table;
 char buf[TEXTBUFSIZE];
 char *bufptr;
 GtkAccelGroup *accelerator_group;

  DBG(DBG_proc, "xsane_info_dialog\n");

  sane_get_parameters(xsane.dev, &xsane.param); /* update xsane.param */

  info_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(info_dialog), GTK_WIN_POS_CENTER);
  gtk_window_set_resizable(GTK_WINDOW(info_dialog), FALSE);
  g_signal_connect(G_OBJECT(info_dialog), "destroy", G_CALLBACK(xsane_close_info_callback), info_dialog);
  snprintf(buf, sizeof(buf), "%s %s %s", xsane.prog_name, WINDOW_INFO, xsane.device_text);
  gtk_window_set_title(GTK_WINDOW(info_dialog), buf);
  gtk_container_set_border_width(GTK_CONTAINER(info_dialog), 5);

  accelerator_group = gtk_accel_group_new();
  gtk_window_add_accel_group(GTK_WINDOW(info_dialog), accelerator_group); 

  xsane_set_window_icon(info_dialog, 0);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_container_add(GTK_CONTAINER(info_dialog), vbox);
  gtk_widget_show(vbox);

  frame = gtk_frame_new(TEXT_SCANNER_BACKEND);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_box_pack_start(GTK_BOX(vbox), frame, FALSE, FALSE, 5);
  gtk_widget_show(frame);

  framebox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(framebox), FALSE);
  gtk_container_add(GTK_CONTAINER(frame), framebox);
  gtk_widget_show(framebox);

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(framebox), hbox, TRUE, TRUE, 5);
  gtk_widget_show(hbox);

  table = gtk_table_new(6, 2, FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), table, FALSE, FALSE, 5);
  gtk_widget_show(table);

  snprintf(buf, sizeof(buf), TEXT_VENDOR);
  (void)xsane_info_table_text_new(table, buf, 0, 0);
  snprintf(buf, sizeof(buf), "%s", xsane.devlist[xsane.selected_dev]->vendor);
  (void)xsane_info_table_text_new(table, buf, 1, 0);

  snprintf(buf, sizeof(buf), TEXT_MODEL);
  (void)xsane_info_table_text_new(table, buf, 0, 1);
  snprintf(buf, sizeof(buf), "%s", xsane.devlist[xsane.selected_dev]->model);
  (void)xsane_info_table_text_new(table, buf, 1, 1);

  snprintf(buf, sizeof(buf), TEXT_TYPE);
  (void)xsane_info_table_text_new(table, buf, 0, 2);
  snprintf(buf, sizeof(buf), "%s", _(xsane.devlist[xsane.selected_dev]->type));
  (void)xsane_info_table_text_new(table, buf, 1, 2);

  snprintf(buf, sizeof(buf), TEXT_DEVICE);
  (void)xsane_info_table_text_new(table, buf, 0, 3);
  bufptr = strrchr(xsane.devlist[xsane.selected_dev]->name, ':');
  if (bufptr)
  {
    snprintf(buf, sizeof(buf), "%s", bufptr+1);
  }
  else
  {
    snprintf(buf, sizeof(buf), "%s", xsane.devlist[xsane.selected_dev]->name);
  }
  (void)xsane_info_table_text_new(table, buf, 1, 3);

  snprintf(buf, sizeof(buf), "%s", xsane.devlist[xsane.selected_dev]->name);
  bufptr = strrchr(buf, ':');
  if (bufptr)
  {
    *bufptr = 0; 
    (void)xsane_info_table_text_new(table, buf, 1, 4);
    snprintf(buf, sizeof(buf), TEXT_LOADED_BACKEND);
    (void)xsane_info_table_text_new(table, buf, 0, 4);
  }

  snprintf(buf, sizeof(buf), TEXT_SANE_VERSION);
  (void)xsane_info_table_text_new(table, buf, 0, 5);
  snprintf(buf, sizeof(buf), "%d.%d.%d",SANE_VERSION_MAJOR(xsane.sane_backend_versioncode),
                                SANE_VERSION_MINOR(xsane.sane_backend_versioncode),
                                SANE_VERSION_BUILD(xsane.sane_backend_versioncode));
  (void)xsane_info_table_text_new(table, buf, 1, 5);


  frame = gtk_frame_new(TEXT_RECENT_VALUES);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_box_pack_start(GTK_BOX(vbox), frame, FALSE, FALSE, 5);
  gtk_widget_show(frame);

  framebox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(framebox), FALSE);
  gtk_container_add(GTK_CONTAINER(frame), framebox);
  gtk_widget_show(framebox);

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(framebox), hbox, TRUE, TRUE, 5);
  gtk_widget_show(hbox);

  table = gtk_table_new(4, 2, FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), table, FALSE, FALSE, 5);
  gtk_widget_show(table);

  if ((xsane.xsane_channels > 1) && (xsane.scanner_gamma_color)) /* color gamma correction by scanner */
  {
   const SANE_Option_Descriptor *opt;

    snprintf(buf, sizeof(buf), TEXT_GAMMA_CORR_BY);
    (void)xsane_info_table_text_new(table, buf, 0, 0);
    snprintf(buf, sizeof(buf), TEXT_SCANNER);
    (void)xsane_info_table_text_new(table, buf, 1, 0);

    opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.gamma_vector_r);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_INPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 1);
    snprintf(buf, sizeof(buf), "%d bit", (int) (0.5 + log((double)opt->size / sizeof(opt->type)) / log(2.0)));
    (void)xsane_info_table_text_new(table, buf, 1, 1);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_OUTPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 2);
    snprintf(buf, sizeof(buf), "%d bit", (int) (0.5 + log1p(opt->constraint.range->max) / log(2.0)));
    (void)xsane_info_table_text_new(table, buf, 1, 2);
  }
  else if ((xsane.xsane_channels == 1) && (xsane.scanner_gamma_gray)) /* gray gamma correction by scanner */
  {
   const SANE_Option_Descriptor *opt;

    snprintf(buf, sizeof(buf), TEXT_GAMMA_CORR_BY);
    (void)xsane_info_table_text_new(table, buf, 0, 0);
    snprintf(buf, sizeof(buf), TEXT_SCANNER);
    (void)xsane_info_table_text_new(table, buf, 1, 0);
    
    opt = xsane_get_option_descriptor(xsane.dev, xsane.well_known.gamma_vector);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_INPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 1);
    snprintf(buf, sizeof(buf), "%d bit", (int) (0.5 + log((double)opt->size / sizeof(opt->type)) / log(2.0)));
    (void)xsane_info_table_text_new(table, buf, 1, 1);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_OUTPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 2);
    snprintf(buf, sizeof(buf), "%d bit", (int) (0.5 + log1p(opt->constraint.range->max) / log(2.0)));
    (void)xsane_info_table_text_new(table, buf, 1, 2);
  }
  else if (xsane.param.depth != 1) /* gamma correction by xsane */
  {
    snprintf(buf, sizeof(buf), TEXT_GAMMA_CORR_BY);
    (void)xsane_info_table_text_new(table, buf, 0, 0);
    snprintf(buf, sizeof(buf), TEXT_SOFTWARE_XSANE);
    (void)xsane_info_table_text_new(table, buf, 1, 0);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_INPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 1);
    snprintf(buf, sizeof(buf), "%d bit", xsane.param.depth);
    (void)xsane_info_table_text_new(table, buf, 1, 1);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_OUTPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 2);
/*    snprintf(buf, sizeof(buf), "%d bit", 8); */
    snprintf(buf, sizeof(buf), "%d bit", xsane.param.depth); 
    (void)xsane_info_table_text_new(table, buf, 1, 2);
  }
  else /* no gamma enhancement */
  {
    snprintf(buf, sizeof(buf), TEXT_GAMMA_CORR_BY);
    (void)xsane_info_table_text_new(table, buf, 0, 0);
    snprintf(buf, sizeof(buf), TEXT_NONE);
    (void)xsane_info_table_text_new(table, buf, 1, 0);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_INPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 1);
    snprintf(buf, sizeof(buf), TEXT_NONE);
    (void)xsane_info_table_text_new(table, buf, 1, 1);

    snprintf(buf, sizeof(buf), TEXT_GAMMA_OUTPUT_DEPTH);
    (void)xsane_info_table_text_new(table, buf, 0, 2);
    snprintf(buf, sizeof(buf), TEXT_NONE);
    (void)xsane_info_table_text_new(table, buf, 1, 2);
  }

  snprintf(buf, sizeof(buf), TEXT_SCANNER_OUTPUT_DEPTH);
  (void)xsane_info_table_text_new(table, buf, 0, 3);
  snprintf(buf, sizeof(buf), "%d bit", xsane.param.depth);
  (void)xsane_info_table_text_new(table, buf, 1, 3);

  frame = gtk_frame_new(TEXT_OUTPUT_FORMATS);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_box_pack_start(GTK_BOX(vbox), frame, FALSE, FALSE, 5);
  gtk_widget_show(frame);

  framebox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(framebox), FALSE);
  gtk_container_add(GTK_CONTAINER(frame), framebox);
  gtk_widget_show(framebox);

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(framebox), hbox, TRUE, TRUE, 5);
  gtk_widget_show(hbox);

  table = gtk_table_new(2, 2, FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), table, FALSE, FALSE, 5);
  gtk_widget_show(table);

  snprintf(buf, sizeof(buf), TEXT_8BIT_FORMATS);
  (void)xsane_info_table_text_new(table, buf, 0, 0);

  bufptr=buf;

#ifdef HAVE_LIBJPEG
  sprintf(bufptr, "JPEG, ");
  bufptr += strlen(bufptr);
#endif

  sprintf(bufptr, "PDF, ");
  bufptr += strlen(bufptr);

#ifdef HAVE_LIBPNG
#ifdef HAVE_LIBZ
  sprintf(bufptr, "PNG, ");
  bufptr += strlen(bufptr);
#endif
#endif

  sprintf(bufptr, "PNM, ");
  bufptr += strlen(bufptr);

  sprintf(bufptr, "PS, ");
  bufptr += strlen(bufptr);

#ifdef SUPPORT_RGBA
  sprintf(bufptr, "RGBA, ");
  bufptr += strlen(bufptr);
#endif

#ifdef HAVE_LIBTIFF
  sprintf(bufptr, "TIFF, ");
  bufptr += strlen(bufptr);
#endif

  sprintf(bufptr, "TXT, ");
  bufptr += strlen(bufptr);

  bufptr--;
  bufptr--;
  *bufptr = 0; /* erase last comma */

  (void)xsane_info_table_text_new(table, buf, 1, 0);

  snprintf(buf, sizeof(buf), TEXT_16BIT_FORMATS);
  (void)xsane_info_table_text_new(table, buf, 0, 1);

  bufptr=buf;

#ifdef HAVE_LIBPNG
#ifdef HAVE_LIBZ
  sprintf(bufptr, "PNG, ");
  bufptr += strlen(bufptr);
#endif
#endif

  sprintf(bufptr, "PNM, ");
  bufptr += strlen(bufptr);

#ifdef SUPPORT_RGBA
  sprintf(bufptr, "RGBA, ");
  bufptr += strlen(bufptr);
#endif

#ifdef HAVE_LIBTIFF
  sprintf(bufptr, "TIFF, ");
  bufptr += strlen(bufptr);
#endif

  bufptr--;
  bufptr--;
  *bufptr = 0; /* erase last comma */

  (void)xsane_info_table_text_new(table, buf, 1, 1);

/*  gtk_label_set_text((GtkLabel *)label, "HALLO"); */


  button = gtk_button_new_with_mnemonic(dgettext( "gtk30", "_Close"));
  GtkWidget *close_icon = gtk_image_new_from_icon_name("window-close",GTK_ICON_SIZE_BUTTON);
  gtk_button_set_image(GTK_BUTTON(button), close_icon);
  gtk_widget_add_accelerator(button, "clicked", accelerator_group, GDK_KEY_Escape, 0, DEF_GTK_ACCEL_LOCKED);  
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_close_info_callback), info_dialog);
  gtk_box_pack_start(GTK_BOX(vbox), button, FALSE, FALSE, 0);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  gtk_widget_show(info_dialog);

  xsane_set_sensitivity(FALSE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *about_dialog = NULL;

static int xsane_close_about_dialog_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_close_about_dialog_callback\n");

  gtk_widget_destroy(about_dialog);
  about_dialog = NULL;

 return FALSE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_about_dialog(GtkWidget *widget, gpointer data)
{
 GtkWidget *vbox, *hbox, *button, *label;
 char buf[1024];
 char filename[PATH_MAX];
 GdkPixbuf *pixbuf;
 GtkAccelGroup *accelerator_group;

  DBG(DBG_proc, "xsane_about_dialog\n");

  if (about_dialog)
  {
    return;
  }

  about_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(about_dialog), GTK_WIN_POS_CENTER);
  gtk_window_set_resizable(GTK_WINDOW(about_dialog), FALSE);
  g_signal_connect(G_OBJECT(about_dialog), "destroy", G_CALLBACK(xsane_close_about_dialog_callback), NULL);
  snprintf(buf, sizeof(buf), "%s %s", WINDOW_ABOUT_XSANE, xsane.prog_name);
  gtk_window_set_title(GTK_WINDOW(about_dialog), buf);
  gtk_container_set_border_width(GTK_CONTAINER(about_dialog), 5);

  accelerator_group = gtk_accel_group_new();
  gtk_window_add_accel_group(GTK_WINDOW(about_dialog), accelerator_group); 

  xsane_set_window_icon(about_dialog, 0);

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(hbox), TRUE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 5);
  gtk_container_add(GTK_CONTAINER(about_dialog), hbox);
  gtk_widget_show(hbox);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), vbox, FALSE, FALSE, 20);
  gtk_widget_show(vbox);

  /* xsane logo */
  gtk_widget_realize(about_dialog);

  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", 0, "xsane-logo", 0, ".xpm", XSANE_PATH_SYSTEM);
  pixbuf = gdk_pixbuf_new_from_file(filename, NULL);
  if (pixbuf)
  {
    GtkWidget *pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(vbox), pixmapwidget, FALSE, FALSE, 2);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);
  }

  xsane_separator_new(vbox, 5);


  snprintf(buf, sizeof(buf), "XSane %s %s\n"
                             "%s %s\n"
                             "\n"
                             "%s %s\n"
                             "%s %s\n",
                             TEXT_VERSION, XSANE_VERSION,
                             XSANE_COPYRIGHT_SIGN, XSANE_COPYRIGHT_TXT,
                             TEXT_HOMEPAGE, XSANE_HOMEPAGE,
                             TEXT_EMAIL_ADR, XSANE_EMAIL_ADR);

  label = gtk_label_new(buf);
  gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);
  gtk_widget_show(label);


  button = gtk_button_new_with_mnemonic(dgettext( "gtk30", "_Close"));
  GtkWidget *close_icon = gtk_image_new_from_icon_name("window-close",GTK_ICON_SIZE_BUTTON);
  gtk_button_set_image(GTK_BUTTON(button), close_icon);
  gtk_widget_add_accelerator(button, "clicked", accelerator_group, GDK_KEY_Escape, 0, DEF_GTK_ACCEL_LOCKED);  
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_close_about_dialog_callback), NULL);
  gtk_box_pack_start(GTK_BOX(vbox), button, FALSE, FALSE, 0);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  gtk_widget_show(about_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *about_translation_dialog = NULL;

static int xsane_close_about_translation_dialog_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_close_about_translation_dialog_callback\n");

  gtk_widget_destroy(about_translation_dialog);
  about_translation_dialog = NULL;

 return FALSE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_about_translation_dialog(GtkWidget *widget, gpointer data)
{
 GtkWidget *vbox, *hbox, *button, *label;
 char buf[1024];
 char filename[PATH_MAX];
 GdkPixbuf *pixbuf;
 GtkAccelGroup *accelerator_group;

  DBG(DBG_proc, "xsane_about_translation_dialog\n");

  if (about_translation_dialog)
  {
    return;
  }

  about_translation_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(about_translation_dialog), GTK_WIN_POS_CENTER);
  gtk_window_set_resizable(GTK_WINDOW(about_translation_dialog), FALSE);
  g_signal_connect(G_OBJECT(about_translation_dialog), "destroy", G_CALLBACK(xsane_close_about_translation_dialog_callback), NULL);
  snprintf(buf, sizeof(buf), "%s %s", WINDOW_ABOUT_TRANSLATION, xsane.prog_name);
  gtk_window_set_title(GTK_WINDOW(about_translation_dialog), buf);
  gtk_container_set_border_width(GTK_CONTAINER(about_translation_dialog), 5);

  accelerator_group = gtk_accel_group_new();
  gtk_window_add_accel_group(GTK_WINDOW(about_translation_dialog), accelerator_group); 

  xsane_set_window_icon(about_translation_dialog, 0);

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(hbox), TRUE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 5);
  gtk_container_add(GTK_CONTAINER(about_translation_dialog), hbox);
  gtk_widget_show(hbox);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), vbox, FALSE, FALSE, 20);
  gtk_widget_show(vbox);

  /* xsane logo */
  gtk_widget_realize(about_translation_dialog);

  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", 0, "xsane-logo", 0, ".xpm", XSANE_PATH_SYSTEM);
  pixbuf = gdk_pixbuf_new_from_file(filename, NULL);
  if (pixbuf)
  {
    GtkWidget *pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(vbox), pixmapwidget, FALSE, FALSE, 2);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);
  }

  xsane_separator_new(vbox, 5);

  snprintf(buf, sizeof(buf), "%s\n"
                             "%s",
                             TEXT_TRANSLATION,
                             TEXT_TRANSLATION_INFO);

  label = gtk_label_new(buf);
  gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);
  gtk_widget_show(label);

  button = gtk_button_new_with_mnemonic(dgettext( "gtk30", "_Close"));
  GtkWidget *close_icon = gtk_image_new_from_icon_name("window-close",GTK_ICON_SIZE_BUTTON);
  gtk_button_set_image(GTK_BUTTON(button), close_icon);
  gtk_widget_add_accelerator(button, "clicked", accelerator_group, GDK_KEY_Escape, 0, DEF_GTK_ACCEL_LOCKED);  
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_close_about_translation_dialog_callback), NULL);
  gtk_box_pack_start(GTK_BOX(vbox), button, FALSE, FALSE, 0);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  gtk_widget_show(about_translation_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_pref_toggle_tooltips(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_pref_toggle_tooltips\n");

  preferences.tooltips_enabled = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  xsane_back_gtk_set_tooltips(preferences.tooltips_enabled);
  xsane_pref_save();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_eula(GtkWidget *widget, gpointer data)
{
  xsane_display_eula(0);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_gpl(GtkWidget *widget, gpointer data)
{
  xsane_display_gpl();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_close_fds_for_exec(signed int first_fd_to_leave_open, ...)
{
 int open_max;
 signed int i;

 va_list ap;
 unsigned char *close_fds;

  open_max = (int) sysconf (_SC_OPEN_MAX);

  close_fds = malloc ((size_t) open_max);

  memset (close_fds, 1, (size_t) open_max);

  va_start (ap, first_fd_to_leave_open);

  for (i = first_fd_to_leave_open; i >= 0; i = va_arg (ap, signed int)) {
    if (i < open_max)
      close_fds[i] = 0;
  }

  va_end (ap);

  DBG(DBG_info, "closing unneeded file descriptors\n");

  for (i = 0; i < open_max; i++) {
    if (close_fds[i])
      close (i);
  }

  free (close_fds);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_doc_via_nsr(GtkWidget *widget, gpointer data) /* show via netscape remote */
{
 char *name = (char *) data;
 char buf[BIGTEXTBUFSIZE]; // size: make C compiler happy
 pid_t pid;
 char *arg[5];
 struct stat st;
 char netscape_lock_path[PATH_MAX];

  DBG(DBG_proc, "xsane_show_doc_via_nsr(%s)\n", name);


  /* at first we have to test if netscape is running */
  /* a simple way is to take a look at ~/.netscape/lock */
  /* when this is a link we can assume that netscape is running */

  if (getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)) != NULL) /* $HOME defined? */
  {
    snprintf(netscape_lock_path, sizeof(netscape_lock_path), "%s%c.netscape%clock",
             getenv(STRINGIFY(ENVIRONMENT_HOME_DIR_NAME)), SLASH, SLASH); 
  }
  else
  {
    *netscape_lock_path = 0; /* empty path */
  }

#ifdef HAVE_LSTAT
  if ((strlen(netscape_lock_path) > 0) && (lstat(netscape_lock_path, &st) == 0)) /*  netscape is running */
#else
  if ((strlen(netscape_lock_path) > 0) && (stat(netscape_lock_path, &st) == 0)) /*  netscape is running */
#endif
  {
    DBG(DBG_proc, "xsane_show_doc_via_nsr: netscape is running\n");
    snprintf(buf, sizeof(buf), "openFile(%s, new-window)", name);
    arg[0] = "netscape";
    arg[1] = "-no-about-splash";
    arg[2] = "-remote";
    arg[3] = buf;
    arg[4] = 0;
 
    pid = fork();
 
    if (pid == 0) /* new process */
    {
     FILE *ipc_file = NULL;

      if (xsane.ipc_pipefd[0])
      {
        close(xsane.ipc_pipefd[0]); /* close reading end of pipe */
        ipc_file = fdopen(xsane.ipc_pipefd[1], "w");
      }

      xsane_close_fds_for_exec (1, 2, xsane.ipc_pipefd[1], -1);

      DBG(DBG_info, "trying to change user id for new subprocess:\n");
      DBG(DBG_info, "old effective uid = %d\n", (int) geteuid());
      if (!setuid(getuid()))
      {
		DBG(DBG_info, "new effective uid = %d\n", (int) geteuid());

		execvp(arg[0], arg); /* does not return if successfully */
		DBG(DBG_error, "%s %s\n", ERR_FAILED_EXEC_DOC_VIEWER, preferences.browser);
      }
      else
      {
    	DBG(DBG_error, "%s %s\n", ERR_FAILED_PRIV_DOC_VIEWER, preferences.browser);
      }

      /* send error message via IPC pipe to parent process */
      if (ipc_file)
      {
        fprintf(ipc_file, "%s %s:\n%s", ERR_FAILED_EXEC_DOC_VIEWER, preferences.browser, strerror(errno));
        fflush(ipc_file); /* make sure message is displayed */
        fclose(ipc_file);
      }

      _exit(0); /* do not use exit() here! otherwise gtk gets in trouble */
    }
    else /* parent process */
    {
      xsane_front_gtk_add_process_to_list(pid); /* add pid to child process list */
    }
  }
  else /* netscape not running */
  { 
    DBG(DBG_proc, "xsane_show_doc_via_nsr: netscape is not running, trying to start netscape\n");
    arg[0] = "netscape";
    arg[1] = name;
    arg[2] = 0;
 
    pid = fork();
 
    if (pid == 0) /* new process */
    {
     FILE *ipc_file = NULL;

      if (xsane.ipc_pipefd[0])
      {
        close(xsane.ipc_pipefd[0]); /* close reading end of pipe */
        ipc_file = fdopen(xsane.ipc_pipefd[1], "w");
      }

      xsane_close_fds_for_exec (1, 2, xsane.ipc_pipefd[1], -1);

      DBG(DBG_info, "trying to change user id for new subprocess:\n");
      DBG(DBG_info, "old effective uid = %d\n", (int) geteuid());
      if (!setuid(getuid()))
      {
		DBG(DBG_info, "new effective uid = %d\n", (int) geteuid());

		execvp(arg[0], arg); /* does not return if successfully */
		DBG(DBG_error, "%s %s\n", ERR_FAILED_EXEC_DOC_VIEWER, preferences.browser);
      }
      else
      {
    	DBG(DBG_error, "%s %s\n", ERR_FAILED_PRIV_DOC_VIEWER, preferences.browser);
      }
      /* send error message via IPC pipe to parent process */
      if (ipc_file)
      {
        fprintf(ipc_file, "%s %s:\n%s", ERR_FAILED_EXEC_DOC_VIEWER, preferences.browser, strerror(errno));
        fflush(ipc_file); /* make sure message is displayed */
        fclose(ipc_file);
      }

      _exit(0); /* do not use exit() here! otherwise gtk gets in trouble */
    }
    else /* parent process */
    {
      xsane_front_gtk_add_process_to_list(pid); /* add pid to child process list */
    }
  }

  while (gtk_events_pending())
  {
    gtk_main_iteration();
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */
#if 0
/* may be used to parse command lines for execvp like popen does  */
static char **xsane_parse_command(char *command_line, char *url)
{
 char **argv = NULL;
 char command[1024];
 char *command_pos = command;
 char *arg_end;
 int size = 0;

  snprintf(command, sizeof(command), command_line, url);

  argv = malloc(sizeof(char *) * 2);

  while (command_pos)
  {
    argv = realloc(argv, sizeof(char *) * (size+2));

    arg_end = strchr(command_pos, ' ');
    if (arg_end)
    {
      *arg_end = 0;
    }

    argv[size] = strdup(command_pos);
 
    if (arg_end)
    {
      command_pos = arg_end + 1;
    }
    else
    {
      command_pos = NULL;
    }
   
    size++;
  }

  argv[size] = NULL;

  free(command);

 return (argv);
}
#endif

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_show_doc(GtkWidget *widget, gpointer data)
{
 const char *name = (const char *) data;
 char path[PATH_MAX];
 pid_t pid;
 struct stat st;
 /* translation of language_dir gives the name of the subdirectory in */
 /* which there may be a translation of a documentation */
 const char *language_dir = XSANE_LANGUAGE_DIR;

  DBG(DBG_proc, "xsane_show_doc(%s)\n", name);

  snprintf(path, sizeof(path), "%s/%s/%s-doc.html", STRINGIFY(PATH_XSANE_DOC_DIR), language_dir, name);  
  if (stat(path, &st) != 0) /* test if file does exist */
  {
    snprintf(path, sizeof(path), "%s/%s-doc.html", STRINGIFY(PATH_XSANE_DOC_DIR), name); /* no, we use original doc */
  }

  if (!strcmp(preferences.browser, BROWSER_NETSCAPE))
  {
    xsane_show_doc_via_nsr(widget, (void *) path);
  }
  else
  {
    char *arg[3];
    arg[0] = preferences.browser;
    arg[1] = path;
    arg[2] = 0;

    pid = fork();

    if (pid == 0) /* new process */
    { 
     FILE *ipc_file = NULL;

      if (xsane.ipc_pipefd[0])
      {
        close(xsane.ipc_pipefd[0]); /* close reading end of pipe */
        ipc_file = fdopen(xsane.ipc_pipefd[1], "w");
      }

      xsane_close_fds_for_exec (1, 2, xsane.ipc_pipefd[1], -1);

      DBG(DBG_info, "trying to change user id for new subprocess:\n");
      DBG(DBG_info, "old effective uid = %d\n", (int) geteuid());
      if (!setuid(getuid()))
      {
		DBG(DBG_info, "new effective uid = %d\n", (int) geteuid());

		DBG(DBG_info, "executing %s %s\n", arg[0], arg[1]);
		execvp(arg[0], arg); /* does not return if successfully */
		DBG(DBG_error, "%s %s\n", ERR_FAILED_EXEC_DOC_VIEWER, preferences.browser);
      }
      else
      {
		DBG(DBG_error, "%s %s\n", ERR_FAILED_PRIV_DOC_VIEWER, preferences.browser);
      }

      /* send error message via IPC pipe to parent process */
      if (ipc_file)
      {
        fprintf(ipc_file, "%s %s:\n%s", ERR_FAILED_EXEC_DOC_VIEWER, preferences.browser, strerror(errno));
        fflush(ipc_file); /* make sure message is displayed */
        fclose(ipc_file);
      }

      _exit(0); /* do not use exit() here! otherwise gtk gets in trouble */
    }
    else /* parent process */
    {
      xsane_front_gtk_add_process_to_list(pid); /* add pid to child process list */
    }
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_scan_callback(void)
{
  xsane.scan_rotation = xsane.preview->rotation;
  xsane_scan_dialog(NULL);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_view_build_menu(void)
{
 GtkWidget *menu, *item, *submenu, *subitem;

  DBG(DBG_proc, "xsane_view_build_menu\n");

  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);

  /* show tooltips */

  item = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_TOOLTIPS);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_T, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item), preferences.tooltips_enabled);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);
  g_signal_connect(G_OBJECT(item), "toggled", G_CALLBACK(xsane_pref_toggle_tooltips), NULL);


  /* insert separator: */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);


  /* show resolution list */

  xsane.show_resolution_list_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_RESOLUTIONLIST);
  gtk_widget_add_accelerator(xsane.show_resolution_list_widget, "activate", xsane.accelerator_group, GDK_KEY_L, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_resolution_list_widget), preferences.show_resolution_list);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_resolution_list_widget);
  gtk_widget_set_sensitive(xsane.show_resolution_list_widget, FALSE); /* we only make it active when we have a resolution range */
  gtk_widget_show(xsane.show_resolution_list_widget);
  g_signal_connect(G_OBJECT(xsane.show_resolution_list_widget), "toggled", G_CALLBACK(xsane_show_resolution_list_callback), NULL);


  /* insert separator: */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

#if 0 // not available in gtk3
  /* update policy */

  item = gtk_menu_item_new_with_label(MENU_ITEM_UPDATE_POLICY);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  submenu = gtk_menu_new();

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_POLICY_CONTINUOUS);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (preferences.gtk_update_policy == GTK_UPDATE_CONTINUOUS)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_set_update_policy_callback), (void *) GTK_UPDATE_CONTINUOUS);
  gtk_widget_show(subitem);
  xsane.update_policy_continu = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_POLICY_DISCONTINU);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (preferences.gtk_update_policy == GTK_UPDATE_DISCONTINUOUS)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_set_update_policy_callback), (void *) GTK_UPDATE_DISCONTINUOUS);
  gtk_widget_show(subitem);
  xsane.update_policy_discont = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_POLICY_DELAYED);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (preferences.gtk_update_policy == GTK_UPDATE_DELAYED)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_set_update_policy_callback), (void *) GTK_UPDATE_DELAYED);
  gtk_widget_show(subitem);
  xsane.update_policy_delayed = subitem;

  gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), submenu);


  /* insert separator: */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);
#endif

  /* length unit */

  item = gtk_menu_item_new_with_label(MENU_ITEM_LENGTH_UNIT);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  submenu = gtk_menu_new();

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_LENGTH_MILLIMETERS);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if ( (preferences.length_unit > 0.9) && (preferences.length_unit < 1.1))
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_set_pref_unit_callback), "mm");
  gtk_widget_show(subitem);
  xsane.length_unit_mm = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_LENGTH_CENTIMETERS);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if ( (preferences.length_unit > 9.9) && (preferences.length_unit < 10.1))
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_set_pref_unit_callback), "cm");
  gtk_widget_show(subitem);
  xsane.length_unit_cm = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_LENGTH_INCHES);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if ( (preferences.length_unit > 25.3) && (preferences.length_unit < 25.5))
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_set_pref_unit_callback), "in");
  gtk_widget_show(subitem);
  xsane.length_unit_in = subitem;

  gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), submenu);

  return menu;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_window_build_menu(void)
{
 GtkWidget *menu;

  DBG(DBG_proc, "xsane_window_build_menu\n");

  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);


  /* show preview */

  xsane.show_preview_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_PREVIEW);
  gtk_widget_add_accelerator(xsane.show_preview_widget, "activate", xsane.accelerator_group, GDK_KEY_1, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_preview_widget);
  gtk_widget_show(xsane.show_preview_widget);
  g_signal_connect(G_OBJECT(xsane.show_preview_widget), "toggled", G_CALLBACK(xsane_show_preview_callback), NULL);
 
  /* show histogram */

  xsane.show_histogram_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_HISTOGRAM);
  gtk_widget_add_accelerator(xsane.show_histogram_widget, "activate", xsane.accelerator_group, GDK_KEY_2, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_histogram_widget), preferences.show_histogram);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_histogram_widget);
  gtk_widget_show(xsane.show_histogram_widget);
  g_signal_connect(G_OBJECT(xsane.show_histogram_widget), "toggled", G_CALLBACK(xsane_show_histogram_callback), NULL);

  
#ifdef HAVE_WORKING_GTK_GAMMACURVE
  /* show gamma */

  xsane.show_gamma_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_GAMMA);
  gtk_widget_add_accelerator(xsane.show_gamma_widget, "activate", xsane.accelerator_group, GDK_KEY_3, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_gamma_widget), preferences.show_gamma);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_gamma_widget);
  gtk_widget_show(xsane.show_gamma_widget);
  g_signal_connect(G_OBJECT(xsane.show_gamma_widget), "toggled", G_CALLBACK(xsane_show_gamma_callback), NULL);
#endif

  /* show batch_scan */

  xsane.show_batch_scan_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_BATCH_SCAN);
  gtk_widget_add_accelerator(xsane.show_batch_scan_widget, "activate", xsane.accelerator_group, GDK_KEY_4, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_batch_scan_widget), preferences.show_batch_scan);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_batch_scan_widget);
  gtk_widget_show(xsane.show_batch_scan_widget);
  g_signal_connect(G_OBJECT(xsane.show_batch_scan_widget), "toggled", G_CALLBACK(xsane_show_batch_scan_callback), NULL);
  
  /* show standard options */

  xsane.show_standard_options_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_STANDARDOPTIONS);
  gtk_widget_add_accelerator(xsane.show_standard_options_widget, "activate", xsane.accelerator_group, GDK_KEY_5, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_standard_options_widget), preferences.show_standard_options);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_standard_options_widget);
  gtk_widget_show(xsane.show_standard_options_widget);
  g_signal_connect(G_OBJECT(xsane.show_standard_options_widget), "toggled", G_CALLBACK(xsane_show_standard_options_callback), NULL);


  /* show advanced options */

  xsane.show_advanced_options_widget = gtk_check_menu_item_new_with_label(MENU_ITEM_SHOW_ADVANCEDOPTIONS);
  gtk_widget_add_accelerator(xsane.show_advanced_options_widget, "activate", xsane.accelerator_group, GDK_KEY_6, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_advanced_options_widget), preferences.show_advanced_options);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), xsane.show_advanced_options_widget);
  gtk_widget_show(xsane.show_advanced_options_widget);
  g_signal_connect(G_OBJECT(xsane.show_advanced_options_widget), "toggled", G_CALLBACK(xsane_show_advanced_options_callback), NULL);

  return menu;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_preferences_build_menu(void)
{
 GtkWidget *menu, *item;

  DBG(DBG_proc, "xsane_preferences_build_menu\n");

  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);


  /* XSane setup dialog */

  item = gtk_menu_item_new_with_label(MENU_ITEM_SETUP);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_S, GDK_MOD1_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_setup_dialog), NULL);
  gtk_widget_show(item);

  /* insert separator: */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);


#if 0
  /* change working directory */

  item = gtk_menu_item_new_with_label(MENU_ITEM_CHANGE_WORKING_DIR);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_D, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_change_working_directory), NULL);
  gtk_widget_show(item);

  /* insert separator: */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);
#endif

#ifdef HAVE_LIBLCMS
  /* enable color management */

  item = gtk_check_menu_item_new_with_label(MENU_ITEM_ENABLE_COLOR_MANAGEMENT);
  g_signal_connect(G_OBJECT(item), "toggled", G_CALLBACK(xsane_enable_color_management_callback), NULL);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);
  xsane.enable_color_management_widget = item;
#endif


  /* edit medium definitions */

  item = gtk_check_menu_item_new_with_label(MENU_ITEM_EDIT_MEDIUM_DEF);
  g_signal_connect(G_OBJECT(item), "toggled", G_CALLBACK(xsane_edit_medium_definition_callback), NULL);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);
  xsane.edit_medium_definition_widget = item;

  /* insert separator: */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  /* Save device setting */

  item = gtk_menu_item_new_with_label(MENU_ITEM_SAVE_DEVICE_SETTINGS);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_P, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_device_preferences_save), NULL);
  gtk_widget_show(item);

  /* Load device setting */

  item = gtk_menu_item_new_with_label(MENU_ITEM_LOAD_DEVICE_SETTINGS);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_G, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_device_preferences_load), NULL);
  gtk_widget_show(item);

  return menu;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_help_build_menu(void)
{
 GtkWidget *menu, *item;

  DBG(DBG_proc, "xsane_help_build_menu\n");

  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);



  /* XSane doc -> html viewer */

  item = gtk_menu_item_new_with_label(MENU_ITEM_XSANE_DOC);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_show_doc), (void *) "sane-xsane");
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F1, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);


  /* separator */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);


  /* problems -> html viewer */

  item = gtk_menu_item_new_with_label(MENU_ITEM_PROBLEMS);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_show_doc), (void *) "sane-problems");
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F4, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);


  /* scantips -> html viewer */

  item = gtk_menu_item_new_with_label(MENU_ITEM_SCANTIPS);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_show_doc), (void *) "sane-scantips");
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F5, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);


  /* separator */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);


  /* XSane about dialog */

  item = gtk_menu_item_new_with_label(MENU_ITEM_ABOUT_XSANE);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_about_dialog), NULL);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F6, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);

  /* XSane about translation dialog */

  item = gtk_menu_item_new_with_label(MENU_ITEM_ABOUT_TRANSLATION);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_about_translation_dialog), NULL);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F7, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);


  /* separator */

  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);


  /* XSane eula */

  item = gtk_menu_item_new_with_label(MENU_ITEM_XSANE_EULA);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_show_eula), NULL);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F8, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);

  /* gpl */

  item = gtk_menu_item_new_with_label(MENU_ITEM_XSANE_GPL);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_show_gpl), NULL);
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_F9, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(item);


  return menu;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_panel_build()
{
 GtkWidget *standard_vbox;
 GtkWidget *advanced_vbox;
 GtkWidget *standard_parent;
 GtkWidget *advanced_parent;
 GtkWidget *parent, *button, *label;
 const SANE_Option_Descriptor *opt;
 SANE_Handle dev = xsane.dev;
 double dval, dmin, dmax, dquant;
 char *buf, str[16], title[TEXTBUFSIZE];
 DialogElement *elem;
 SANE_Word quant, val;
 SANE_Status status;
 SANE_Int num_words;
 char **str_list;
 int i, j;

  DBG(DBG_proc, "xsane_panel_build\n");

  /* reset well-known options: */
  xsane.well_known.scanmode        = -1;
  xsane.well_known.scansource      = -1;
  xsane.well_known.preview         = -1;
  xsane.well_known.dpi             = -1;
  xsane.well_known.dpi_x           = -1;
  xsane.well_known.dpi_y           = -1;
  xsane.well_known.coord[xsane_back_gtk_TL_X] = -1;
  xsane.well_known.coord[xsane_back_gtk_TL_Y] = -1;
  xsane.well_known.coord[xsane_back_gtk_BR_X] = -1;
  xsane.well_known.coord[xsane_back_gtk_BR_Y] = -1;
  xsane.well_known.gamma_vector    = -1;
  xsane.well_known.gamma_vector_r  = -1;
  xsane.well_known.gamma_vector_g  = -1;
  xsane.well_known.gamma_vector_b  = -1;
  xsane.well_known.bit_depth       = -1;
  xsane.well_known.threshold       = -1;
  xsane.well_known.shadow          = -1;
  xsane.well_known.shadow_r        = -1;
  xsane.well_known.shadow_g        = -1;
  xsane.well_known.shadow_b        = -1;
  xsane.well_known.highlight       = -1;
  xsane.well_known.highlight_r     = -1;
  xsane.well_known.highlight_g     = -1;
  xsane.well_known.highlight_b     = -1;
  xsane.well_known.batch_scan_start     = -1;
  xsane.well_known.batch_scan_loop      = -1;
  xsane.well_known.batch_scan_end       = -1;
  xsane.well_known.batch_scan_next_tl_y = -1;


  /* standard options */
  xsane.standard_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(xsane.standard_hbox), FALSE);
  gtk_widget_show(xsane.standard_hbox);
  standard_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(standard_vbox), FALSE);
  gtk_widget_show(standard_vbox);
/*  gtk_box_pack_start(GTK_BOX(xsane.standard_hbox), standard_vbox, FALSE, FALSE, 0); */ /* make frame fixed */
  gtk_box_pack_start(GTK_BOX(xsane.standard_hbox), standard_vbox, TRUE, TRUE, 0); /* make frame sizeable */

  /* advanced options */
  xsane.advanced_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(xsane.advanced_hbox), FALSE);
  gtk_widget_show(xsane.advanced_hbox);
  advanced_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(advanced_vbox), FALSE);
  gtk_widget_show(advanced_vbox);
/*   gtk_box_pack_start(GTK_BOX(xsane.advanced_hbox), advanced_vbox, FALSE, FALSE, 0); */ /* make frame fixed */
  gtk_box_pack_start(GTK_BOX(xsane.advanced_hbox), advanced_vbox, TRUE, TRUE, 0); /* make frame sizeable */

#if 0
  /* free gamma curve */
  xsane.gamma_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(xsane.gamma_hbox), FALSE);
  gtk_widget_show(xsane.gamma_hbox);
  gamma_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(gamma_vbox), FALSE);
  gtk_widget_show(gamma_vbox);
/*   gtk_box_pack_start(GTK_BOX(xsane.gamma_hbox), gamma_vbox, FALSE, FALSE, 0); */ /* make frame fixed */
  gtk_box_pack_start(GTK_BOX(xsane.gamma_hbox), gamma_vbox, TRUE, TRUE, 0); /* make frame sizeable */
#endif

  standard_parent = standard_vbox;
  advanced_parent = advanced_vbox;
  for (i = 1; i < xsane.num_elements; ++i)
  {
    opt = xsane_get_option_descriptor(dev, i);
    if (!SANE_OPTION_IS_ACTIVE(opt->cap))
    {
      continue;
    }

    /* pick up well-known options as we go: */
    if (opt->name)
    {
      if (strcmp(opt->name, SANE_NAME_PREVIEW) == 0 && opt->type == SANE_TYPE_BOOL)
      {
        xsane.well_known.preview = i;
        continue;
      }
      else if (strcmp(opt->name, SANE_NAME_SCAN_RESOLUTION) == 0
               && opt->unit == SANE_UNIT_DPI && (opt->type == SANE_TYPE_INT || opt->type == SANE_TYPE_FIXED))
        xsane.well_known.dpi = i;
      else if (strcmp(opt->name, SANE_NAME_SCAN_X_RESOLUTION) == 0
               && opt->unit == SANE_UNIT_DPI && (opt->type == SANE_TYPE_INT || opt->type == SANE_TYPE_FIXED))
        xsane.well_known.dpi_x = i;
      else if (strcmp(opt->name, SANE_NAME_SCAN_Y_RESOLUTION) == 0
               && opt->unit == SANE_UNIT_DPI && (opt->type == SANE_TYPE_INT || opt->type == SANE_TYPE_FIXED))
        xsane.well_known.dpi_y = i;
      else if (strcmp (opt->name, SANE_NAME_SCAN_MODE) == 0)
        xsane.well_known.scanmode = i;
      else if (strcmp (opt->name, SANE_NAME_SCAN_SOURCE) == 0)
        xsane.well_known.scansource = i;
      else if (strcmp (opt->name, SANE_NAME_SCAN_TL_X) == 0)
        xsane.well_known.coord[xsane_back_gtk_TL_X] = i;
      else if (strcmp (opt->name, SANE_NAME_SCAN_TL_Y) == 0)
        xsane.well_known.coord[xsane_back_gtk_TL_Y] = i;
      else if (strcmp (opt->name, SANE_NAME_SCAN_BR_X) == 0)
        xsane.well_known.coord[xsane_back_gtk_BR_X] = i;
      else if (strcmp (opt->name, SANE_NAME_SCAN_BR_Y) == 0)
        xsane.well_known.coord[xsane_back_gtk_BR_Y] = i;
      else if (strcmp (opt->name, SANE_NAME_GAMMA_VECTOR) == 0)
        xsane.well_known.gamma_vector = i;
      else if (strcmp (opt->name, SANE_NAME_GAMMA_VECTOR_R) == 0)
        xsane.well_known.gamma_vector_r = i;
      else if (strcmp (opt->name, SANE_NAME_GAMMA_VECTOR_G) == 0)
        xsane.well_known.gamma_vector_g = i;
      else if (strcmp (opt->name, SANE_NAME_GAMMA_VECTOR_B) == 0)
        xsane.well_known.gamma_vector_b = i;
      else if (strcmp (opt->name, SANE_NAME_BIT_DEPTH) == 0)
        xsane.well_known.bit_depth = i;
      else if (strcmp (opt->name, SANE_NAME_THRESHOLD) == 0)
        xsane.well_known.threshold = i;
      else if (strcmp (opt->name, SANE_NAME_HIGHLIGHT) == 0)
        xsane.well_known.highlight = i;
      else if (strcmp (opt->name, SANE_NAME_HIGHLIGHT_R) == 0)
        xsane.well_known.highlight_r = i;
      else if (strcmp (opt->name, SANE_NAME_HIGHLIGHT_G) == 0)
        xsane.well_known.highlight_g = i;
      else if (strcmp (opt->name, SANE_NAME_HIGHLIGHT_B) == 0)
        xsane.well_known.highlight_b = i;
      else if (strcmp (opt->name, SANE_NAME_SHADOW) == 0)
        xsane.well_known.shadow = i;
      else if (strcmp (opt->name, SANE_NAME_SHADOW_R) == 0)
        xsane.well_known.shadow_r = i;
      else if (strcmp (opt->name, SANE_NAME_SHADOW_G) == 0)
        xsane.well_known.shadow_g = i;
      else if (strcmp (opt->name, SANE_NAME_SHADOW_B) == 0)
        xsane.well_known.shadow_b = i;
      else if (strcmp (opt->name, SANE_NAME_BATCH_SCAN_START) == 0)
        xsane.well_known.batch_scan_start = i;
      else if (strcmp (opt->name, SANE_NAME_BATCH_SCAN_LOOP) == 0)
        xsane.well_known.batch_scan_loop = i;
      else if (strcmp (opt->name, SANE_NAME_BATCH_SCAN_END) == 0)
        xsane.well_known.batch_scan_end = i;
      else if (strcmp (opt->name, SANE_NAME_BATCH_SCAN_NEXT_TL_Y) == 0)
        xsane.well_known.batch_scan_next_tl_y = i;
    }

    elem = xsane.element + i;

    if (opt->unit == SANE_UNIT_NONE)
    {
      snprintf(title, sizeof(title), "%s", _BGT(opt->title));
    }
    else
    {
      snprintf(title, sizeof(title), "%s [%s]", _BGT(opt->title), xsane_back_gtk_unit_string(opt->unit));
    }

    if (opt->cap & SANE_CAP_ADVANCED)
    {
      parent = advanced_parent;
    }
    else
    {
      parent = standard_parent;
    }

    switch (opt->type)
    {
      case SANE_TYPE_GROUP:
        /* group a set of options */
        if (opt->cap & SANE_CAP_ADVANCED)
        {
          /* advanced group: put all options to the advanced options window */
          standard_parent = xsane_back_gtk_group_new(advanced_vbox, title);
          advanced_parent = standard_parent;
          elem->widget = standard_parent;
        }
        else
        {
          /* we create the group twice. if no option is defined in one of this groups */
          /* then the group is not shown */

           /* standard group: put standard options to the standard options window */
          standard_parent = xsane_back_gtk_group_new(standard_vbox, title);
          elem->widget = standard_parent;

          /* standard group: put advanced options to the advanced options window */
          advanced_parent = xsane_back_gtk_group_new(advanced_vbox, title);
          elem->widget2 = advanced_parent;
        }
        break;

      case SANE_TYPE_BOOL:
        if (!opt->name)
        {
          DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_BOOL\n", i);
          DBG(DBG_error, "=> %s\n", ERR_OPTION_NAME_NULL);
          DBG(DBG_error, "=> %s\n", ERR_BACKEND_BUG);
         break;
        }

        if ( (strcmp(opt->name, SANE_NAME_BATCH_SCAN_START)  ) && /* do not show batch scan options */
             (strcmp(opt->name, SANE_NAME_BATCH_SCAN_LOOP)  ) && 
             (strcmp(opt->name, SANE_NAME_BATCH_SCAN_END)  ) )
        {
          assert(opt->size == sizeof(SANE_Word));
          status = xsane_control_option(xsane.dev, i, SANE_ACTION_GET_VALUE, &val, 0);
          if (status != SANE_STATUS_GOOD)
          {
            goto get_value_failed;
          }
          xsane_back_gtk_button_new(parent, title, val, elem, _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
          gtk_widget_show(gtk_widget_get_parent(parent));
        }
       break;

      case SANE_TYPE_INT:
        if (!opt->name)
        {
          DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_INT\n", i);
          DBG(DBG_error, "=> %s\n", ERR_OPTION_NAME_NULL);
          DBG(DBG_error, "=> %s\n", ERR_BACKEND_BUG);
         break;
        }

        if (opt->size != sizeof(SANE_Word))
        {
          break;
        }

        status = xsane_control_option(xsane.dev, i, SANE_ACTION_GET_VALUE, &val, 0);
        if (status != SANE_STATUS_GOOD)
        {
          goto get_value_failed;
        }

        switch (opt->constraint_type)
        {
          case SANE_CONSTRAINT_NONE:
            xsane_back_gtk_value_new(parent, title, (gdouble) val, 1,
                      (opt->cap & SANE_CAP_AUTOMATIC), elem, _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
            gtk_widget_show(gtk_widget_get_parent(parent));
           break;

          case SANE_CONSTRAINT_RANGE:
            if ( (strcmp(opt->name, SANE_NAME_SCAN_RESOLUTION)  ) && /* do not show resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_X_RESOLUTION)) && /* do not show x-resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_Y_RESOLUTION)) )  /* do not show y-resolution */
            {
              /* use a scale */
              quant = opt->constraint.range->quant;
              if (quant == 0)
              {
                quant = 1; /* we have integers */
              }

              xsane_back_gtk_range_new(parent, title, (double) val, (double) opt->constraint.range->min, (double) opt->constraint.range->max, (double) quant,
                        (opt->cap & SANE_CAP_AUTOMATIC), elem, _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
              gtk_widget_show(gtk_widget_get_parent(parent));
            }
           break;

          case SANE_CONSTRAINT_WORD_LIST:
            if ( (strcmp(opt->name, SANE_NAME_SCAN_RESOLUTION)  ) && /* do not show resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_X_RESOLUTION)) && /* do not show x-resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_Y_RESOLUTION)) )  /* do not show y-resolution */
            {
              /* use a "list-selection" widget */
              num_words = opt->constraint.word_list[0];
              str_list = malloc((size_t) (num_words + 1) * sizeof(str_list[0]));
              for (j = 0; j < num_words; ++j)
              {
                sprintf(str, "%d", opt->constraint.word_list[j + 1]);
                str_list[j] = strdup(str);
              }
              str_list[j] = 0;
              sprintf(str, "%d", val);
              xsane_back_gtk_combobox_new(parent, title, str_list, str, opt->constraint_type, elem, _BGT(opt->desc),
                                          SANE_OPTION_IS_SETTABLE(opt->cap));
              free(str_list);
              gtk_widget_show(gtk_widget_get_parent(parent));
            }
           break;

          default:
            DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_INT\n", i);
            DBG(DBG_error, "=> %s %d!\n", ERR_UNKNOWN_CONSTRAINT_TYPE, opt->constraint_type);
           break;
        }
       break;

      case SANE_TYPE_FIXED:
        if (!opt->name)
        {
          DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_FIXED\n", i);
          DBG(DBG_error, "=> %s\n", ERR_OPTION_NAME_NULL);
          DBG(DBG_error, "=> %s\n", ERR_BACKEND_BUG);
         break;
        }

        if (opt->size != sizeof (SANE_Word))
        {
          break;
        }
        status = xsane_control_option(xsane.dev, i, SANE_ACTION_GET_VALUE, &val, 0);
        if (status != SANE_STATUS_GOOD)
        {
          goto get_value_failed;
        }

        switch (opt->constraint_type)
        {
          case SANE_CONSTRAINT_NONE:
            dval = SANE_UNFIX(val);

            if (opt->unit == SANE_UNIT_MM)
            {
              dval /= preferences.length_unit;
            }

            xsane_back_gtk_value_new(parent, title, (double) dval, 0.001, (opt->cap & SANE_CAP_AUTOMATIC), elem,
                                     _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
            gtk_widget_show(gtk_widget_get_parent(parent));
           break;

          case SANE_CONSTRAINT_RANGE:
            if ( (strcmp(opt->name, SANE_NAME_SCAN_RESOLUTION)  ) && /* do not show resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_X_RESOLUTION)) && /* do not show x-resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_Y_RESOLUTION)) && /* do not show y-resolution */
                 ((strcmp(opt->name, SANE_NAME_THRESHOLD) || (xsane.lineart_mode == XSANE_LINEART_STANDARD))) &&
                  /* do not show threshold if user wants the slider in the xsane main window */
                 (strcmp(opt->name, SANE_NAME_BATCH_SCAN_NEXT_TL_Y)  ) /* do not show batch scan options */
               )
            {
              /* use a scale */
              dval   = SANE_UNFIX(val);
              dmin   = SANE_UNFIX(opt->constraint.range->min);
              dmax   = SANE_UNFIX(opt->constraint.range->max);
              dquant = SANE_UNFIX(quant = opt->constraint.range->quant);

              if (opt->unit == SANE_UNIT_MM)
              {
                dval /= preferences.length_unit;
                dmin /= preferences.length_unit;
                dmax /= preferences.length_unit;
                dquant /= preferences.length_unit;
              }

              if (dquant == 0) /* no quantization specified */
              {
                dquant = 0.001; /* display x.3 digits */
              }

              xsane_back_gtk_range_new(parent, title, (double) dval, (double) dmin, (double) dmax, (double) dquant, (opt->cap & SANE_CAP_AUTOMATIC), elem,
                                       _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
              gtk_widget_show(gtk_widget_get_parent(parent));
            }
           break;

          case SANE_CONSTRAINT_WORD_LIST:
            if ( (strcmp(opt->name, SANE_NAME_SCAN_RESOLUTION)  ) && /* do not show resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_X_RESOLUTION)) && /* do not show x-resolution */
                 (strcmp(opt->name, SANE_NAME_SCAN_Y_RESOLUTION)) )  /* do not show y-resolution */
            {
              /* use a "list-selection" widget */
              num_words = opt->constraint.word_list[0];
              str_list = malloc ((size_t) (num_words + 1) * sizeof (str_list[0]));
              for (j = 0; j < num_words; ++j)
              {
                sprintf(str, "%g", SANE_UNFIX(opt->constraint.word_list[j + 1]));
                str_list[j] = strdup(str);
              }
              str_list[j] = 0;
              sprintf(str, "%g", SANE_UNFIX(val));
              xsane_back_gtk_combobox_new(parent, title, str_list, str, opt->constraint_type, elem, _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
              free (str_list);
              gtk_widget_show(gtk_widget_get_parent(parent));
            }
           break;

          default:
            DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_FIXED\n", i);
            DBG(DBG_error, "=> %s %d!\n", ERR_UNKNOWN_CONSTRAINT_TYPE, opt->constraint_type);
           break;
        }
       break;

      case SANE_TYPE_STRING:
        if (!opt->name)
        {
          DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_STRING\n", i);
          DBG(DBG_error, "=> %s\n", ERR_OPTION_NAME_NULL);
          DBG(DBG_error, "=> %s\n", ERR_BACKEND_BUG);
         break;
        }

        if (!opt->size)
        {
          DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_STRING\n", i);
          DBG(DBG_error, "=> %s\n", ERR_OPTION_ZERO_SIZE);
          DBG(DBG_error, "=> %s\n", ERR_BACKEND_BUG);
         break;
        }

        buf = malloc((size_t) opt->size);
        status = xsane_control_option(xsane.dev, i, SANE_ACTION_GET_VALUE, buf, 0);
        if (status != SANE_STATUS_GOOD)
        {
          free(buf);
          goto get_value_failed;
        }

        switch (opt->constraint_type)
        {
          case SANE_CONSTRAINT_STRING_LIST:
            if ( (strcmp (opt->name, SANE_NAME_SCAN_MODE) != 0) &&  /* do not show scanmode */
                 (strcmp (opt->name, SANE_NAME_SCAN_SOURCE) != 0) ) /* do not show scansource */
            {
              /* use a "list-selection" widget */
              xsane_back_gtk_combobox_new(parent, title, (char **) opt->constraint.string_list, buf, opt->constraint_type,
                                          elem, _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
              gtk_widget_show (gtk_widget_get_parent(parent));
            }
           break;

          case SANE_CONSTRAINT_NONE:
            xsane_back_gtk_text_entry_new(parent, title, buf, elem, _BGT(opt->desc), SANE_OPTION_IS_SETTABLE(opt->cap));
            gtk_widget_show (gtk_widget_get_parent(parent));
           break;

          default:
            DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_STRING\n", i);
            DBG(DBG_error, "=> %s %d!\n", ERR_UNKNOWN_CONSTRAINT_TYPE, opt->constraint_type);
           break;
        }
        free(buf);
       break;

      case SANE_TYPE_BUTTON:
        if (!opt->name)
        {
          DBG(DBG_error, "xsane_panel_build: Option %d, type SANE_TYPE_BUTTON\n", i);
          DBG(DBG_error, "=> %s\n", ERR_OPTION_NAME_NULL);
          DBG(DBG_error, "=> %s\n", ERR_BACKEND_BUG);
         break;
        }

        button = gtk_button_new();
        g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_back_gtk_push_button_callback), elem);
        xsane_back_gtk_set_tooltip(button, _BGT(opt->desc));

        label = gtk_label_new(title);
        gtk_container_add(GTK_CONTAINER (button), label);

        gtk_box_pack_start(GTK_BOX (parent), button, FALSE, TRUE, 0);

        gtk_widget_show(label);
        gtk_widget_show(button);

        gtk_widget_set_sensitive(button, SANE_OPTION_IS_SETTABLE(opt->cap));

        elem->widget = button;
        gtk_widget_show(gtk_widget_get_parent(parent));
       break;

      default:
        DBG(DBG_error, "xsane_panel_build: %s %d\n", ERR_UNKNOWN_TYPE, opt->type);
       break;
    }
    continue;

    get_value_failed:
    {
      char msg[TEXTBUFSIZE];

      sprintf(msg, "%s %s: %s.", ERR_GET_OPTION, opt->name, XSANE_STRSTATUS(status));
      xsane_back_gtk_error(msg, TRUE);
    }
  }

  if ((xsane.well_known.dpi_x == -1) && (xsane.well_known.dpi_y != -1))
  {
    xsane.well_known.dpi_x = xsane.well_known.dpi;
  }

  xsane.xsane_hbox = xsane_update_xsane_callback();

  gtk_container_add(GTK_CONTAINER(xsane.xsane_window),    xsane.xsane_hbox);
  gtk_container_add(GTK_CONTAINER(xsane.standard_window), xsane.standard_hbox);
  gtk_container_add(GTK_CONTAINER(xsane.advanced_window), xsane.advanced_hbox);

  xsane_update_histogram(TRUE /* update raw */);
  xsane_update_sliders();

#ifdef HAVE_WORKING_GTK_GAMMACURVE
  xsane_update_gamma_dialog();
#endif
}

/* ---------------------------------------------------------------------------------------------------------------------- */

/* connect to backend and create main dialogs:
 - sane_open
 - create dialog xsane.dialog
 -   build menues
 - create dialog xsane.standard_options_dialog
 - create dialog xsane.advanced_options_dialog
 - create tooltip style
 - create dialog xsane.histogram_dialog
 - create dialog xsane.gamma_dialog
 - create dialog xsane.batch_scan
 - panel_build()
 - create dialog xsane.preview
*/

static void xsane_device_dialog(void)
{
 GtkWidget *hbox, *button, *frame, *infobox, *table;
 GtkWidget *menubar, *menubar_item;
 GtkStyle *current_style;
 const gchar *devname;
 char buf[TEXTBUFSIZE];
 char windowname[TEXTBUFSIZE];
 char devicetext[TEXTBUFSIZE];
 char *cp, *textptr;
 GtkWidget *xsane_window;
 GtkWidget *xsane_vbox_main;
 GtkWidget *xsane_vbox_standard;
 GtkWidget *xsane_vbox_advanced;
 SANE_Status status;
 SANE_Handle sane_handle;

  DBG(DBG_proc, "xsane_device_dialog\n");

  devname = xsane.devlist[xsane.selected_dev]->name;

  status = sane_open(devname, &sane_handle);
  xsane.dev = sane_handle;

  if (status != SANE_STATUS_GOOD)
  {
    snprintf(buf, sizeof(buf), "%s `%s':\n %s.", ERR_DEVICE_OPEN_FAILED, devname, XSANE_STRSTATUS(status));
    xsane_back_gtk_error(buf, TRUE);
    xsane_exit();
    /* will never come to here */
  }

  if (sane_control_option(xsane.dev, 0, SANE_ACTION_GET_VALUE, &xsane.num_elements, 0) != SANE_STATUS_GOOD)
  {
    xsane_back_gtk_error(ERR_OPTION_COUNT, TRUE);
    sane_close(xsane.dev);
    xsane_exit();
    /* will never come to here */
  }

  snprintf(buf, sizeof(buf), "%s", xsane.devlist[xsane.selected_dev]->name);	/* generate "sane-BACKENDNAME" */
  textptr = strrchr(buf, ':'); /* format is midend:midend:midend:backend:device or backend:device */
  if (textptr)
  {
    *textptr = 0; /* erase ":device" at end of text */
    textptr  = strrchr(buf, ':');
    if (textptr) /* midend:backend:device */
    {
      textptr++;
    }
    else /* backend:device */
    {
      textptr = buf;
    }

    xsane.backend = malloc(strlen(textptr)+6);
    sprintf(xsane.backend, "sane-%s", textptr); /* add "sane-" */
    DBG(DBG_info, "Setting backend name \"%s\"\n", xsane.backend);

    xsane.backend_translation = xsane.backend;
    bindtextdomain(xsane.backend_translation, STRINGIFY(SANELOCALEDIR)); /* set path for backend translation texts */
    bind_textdomain_codeset(xsane.backend_translation, "UTF-8");

    if (!strlen(dgettext(xsane.backend_translation, ""))) /* translation not valid, use general translation table */
    {
      xsane.backend_translation = "sane-backends";
      DBG(DBG_info, "Setting general translation table \"sane-backends\" with localedir: %s\n", STRINGIFY(LOCALEDIR));
    }
    else /* we have a valid table for the backend */
    {
      DBG(DBG_info, "Setting backend translation table \"%s\" with localedir: %s\n", xsane.backend_translation, STRINGIFY(LOCALEDIR));
    }
  }
  else /* use general backend name "sane-backends" for sane */
  {
    xsane.backend = strdup("sane-backends");
    DBG(DBG_info, "Setting general backend name \"%s\"\n", xsane.backend);

    xsane.backend_translation = xsane.backend;
    DBG(DBG_info, "Setting general translation table \"sane-backends\" with localedir: %s\n", STRINGIFY(LOCALEDIR));
  }

  bindtextdomain("sane-backends", STRINGIFY(SANELOCALEDIR)); /* set path for backend translation texts */
  bind_textdomain_codeset(xsane.backend_translation, "UTF-8");


  /* create device-text for window titles */

  snprintf(devicetext, sizeof(devicetext), "%s", xsane.devlist[xsane.selected_dev]->model);
  textptr = devicetext + strlen(devicetext);
  while (*(textptr-1) == ' ') /* erase spaces at end of text */
  {
    textptr--;
  }

  *textptr = ':';
  textptr++;
  *textptr = 0;

  if (!strncmp(devname, "net:", 4)) /* network device ? */
  {
    sprintf(textptr, "net:");
    textptr = devicetext + strlen(devicetext);
  }

  cp = strrchr(devname, ':');
  snprintf(buf, sizeof(buf), "/%s", cp ? cp + 1 : devname);
  sprintf(textptr, "%s", (strrchr(buf, '/')+1));

  xsane.device_text = strdup(devicetext);

  /* if no preferences filename is given on commandline create one from devicenaname */
 
  if (!xsane.device_set_filename)
  {
    if (!strcmp(xsane.devlist[xsane.selected_dev]->vendor, TEXT_UNKNOWN))
    {
      snprintf(buf, sizeof(buf), "%s",  xsane.devlist[xsane.selected_dev]->name);
    }
    else
    {
      snprintf(buf, sizeof(buf), "%s:%s", xsane.devlist[xsane.selected_dev]->vendor, xsane.devlist[xsane.selected_dev]->model);
    }
    xsane.device_set_filename = strdup(buf); /* set preferences filename */
  }

  if (xsane.main_window_fixed == -1) /* no command line option given */
  {
    xsane.main_window_fixed = preferences.main_window_fixed;
  }


  /* create the xsane dialog box */

  xsane.dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_move(GTK_WINDOW(xsane.dialog), XSANE_DIALOG_POS_X, XSANE_DIALOG_POS_Y);
  sprintf(windowname, "%s %s %s", xsane.prog_name, XSANE_VERSION, xsane.device_text);
  gtk_window_set_title(GTK_WINDOW(xsane.dialog), (char *) windowname);
  g_signal_connect(G_OBJECT(xsane.dialog), "delete_event", G_CALLBACK(xsane_scan_win_delete), NULL);

  xsane_set_window_icon(xsane.dialog, 0);

  /* create the xsane main window accelerator table */
  xsane.accelerator_group = gtk_accel_group_new();
  xsane_add_main_accel(xsane.dialog);


  /* set the main vbox */
  xsane_window = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(xsane_window), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(xsane_window), 0);
  gtk_container_add(GTK_CONTAINER(xsane.dialog), xsane_window);
  gtk_widget_show(xsane_window);

  /* create the menubar */
  menubar = gtk_menu_bar_new();
  gtk_box_pack_start(GTK_BOX(xsane_window), menubar, FALSE, FALSE, 0);

  /* "Files" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_FILE);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_files_build_menu());
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item);

  /* "Preferences" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_PREFERENCES);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_preferences_build_menu());
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_P, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item);

  /* "View" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_VIEW);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_view_build_menu());
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_V, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item);


  /* "Window" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_WINDOW);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_window_build_menu());
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_V, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item);


  /* "Help" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_HELP);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
 /*  gtk_menu_item_right_justify((GtkMenuItem *) menubar_item); */
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_help_build_menu());
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_H, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item);

  gtk_widget_show(menubar);
  xsane.menubar = menubar;


  if (xsane.main_window_fixed) /* fixed window: use it like it is */
  {
                                              /* shrink grow auto_shrink */
    gtk_window_set_resizable(GTK_WINDOW(xsane.dialog), FALSE);

    xsane_vbox_main = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5); /* we need this to set the wanted borders */
    gtk_box_set_homogeneous(GTK_BOX(xsane_vbox_main), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(xsane_vbox_main), 5);
    gtk_container_add(GTK_CONTAINER(xsane_window), xsane_vbox_main);          
  }
  else /* scrolled window: create a scrolled window and put it into the xsane dialog box */
  {
    gtk_window_set_default_size(GTK_WINDOW(xsane.dialog), XSANE_DIALOG_WIDTH, XSANE_DIALOG_HEIGHT); /* set default size */

                                              /* shrink grow auto_shrink */
    gtk_window_set_resizable(GTK_WINDOW(xsane.dialog), TRUE); /* allow resizing */

    xsane.main_dialog_scrolled = gtk_scrolled_window_new(0, 0);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(xsane.main_dialog_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    gtk_container_add(GTK_CONTAINER(xsane_window), xsane.main_dialog_scrolled);
    gtk_widget_show(xsane.main_dialog_scrolled);

    xsane_vbox_main = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_set_homogeneous(GTK_BOX(xsane_vbox_main), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(xsane_vbox_main), 5);
    gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(xsane.main_dialog_scrolled), xsane_vbox_main);
  }

  /* create  a subwindow so the main dialog keeps its position on rebuilds: */
  xsane.xsane_window = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(xsane.xsane_window), FALSE);
  gtk_box_pack_start(GTK_BOX(xsane_vbox_main), xsane.xsane_window, TRUE, TRUE, 0);
  gtk_widget_show(xsane.xsane_window);

  gtk_widget_show(xsane_vbox_main);

#if 0
  /* add vendor's logo */
  xsane_vendor_pixbuf_new(xsane.dialog->window, xsane_window);
#endif


  /* create the scanner standard options dialog box */

  xsane.standard_options_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_move(GTK_WINDOW(xsane.standard_options_dialog), XSANE_STD_OPTIONS_DIALOG_POS_X, XSANE_STD_OPTIONS_DIALOG_POS_Y);
  sprintf(windowname, "%s %s", WINDOW_STANDARD_OPTIONS, xsane.device_text);
  gtk_window_set_title(GTK_WINDOW(xsane.standard_options_dialog), (char *) windowname);

  gtk_window_set_resizable(GTK_WINDOW(xsane.standard_options_dialog), FALSE);
  g_signal_connect(G_OBJECT(xsane.standard_options_dialog), "delete_event", G_CALLBACK(xsane_standard_option_win_delete), NULL);

  xsane_set_window_icon(xsane.standard_options_dialog, 0);
  xsane_add_main_accel(xsane.standard_options_dialog);

  xsane_vbox_standard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5); /* has been TRUE before I added backend pixmap */
  gtk_box_set_homogeneous(GTK_BOX(xsane_vbox_standard), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(xsane_vbox_standard), 5);
  gtk_container_add(GTK_CONTAINER(xsane.standard_options_dialog), xsane_vbox_standard);
  gtk_widget_show(xsane_vbox_standard);

  /* add vendor's logo */
  xsane_vendor_pixbuf_new(gtk_widget_get_window(xsane.standard_options_dialog), xsane_vbox_standard);

  /* create  a subwindow so the standard dialog keeps its position on rebuilds: */
  xsane.standard_window = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
  gtk_box_set_homogeneous(GTK_BOX(xsane.standard_window), FALSE);
  gtk_box_pack_start(GTK_BOX(xsane_vbox_standard), xsane.standard_window, TRUE, TRUE, 0);
  gtk_widget_show(xsane.standard_window);


  /* create the scanner advanced options dialog box */

  xsane.advanced_options_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_move(GTK_WINDOW(xsane.advanced_options_dialog), XSANE_ADV_OPTIONS_DIALOG_POS_X, XSANE_ADV_OPTIONS_DIALOG_POS_Y);
  sprintf(windowname, "%s %s",WINDOW_ADVANCED_OPTIONS, xsane.device_text);
  gtk_window_set_title(GTK_WINDOW(xsane.advanced_options_dialog), (char *) windowname);

  gtk_window_set_resizable(GTK_WINDOW(xsane.advanced_options_dialog), FALSE);
  g_signal_connect(G_OBJECT(xsane.advanced_options_dialog), "delete_event", G_CALLBACK(xsane_advanced_option_win_delete), NULL);

  xsane_set_window_icon(xsane.advanced_options_dialog, 0);
  xsane_add_main_accel(xsane.advanced_options_dialog);

  xsane_vbox_advanced = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5); /* has been TRUE before I added backend pixmap */
  gtk_box_set_homogeneous(GTK_BOX(xsane_vbox_advanced), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(xsane_vbox_advanced), 5);
  gtk_container_add(GTK_CONTAINER(xsane.advanced_options_dialog), xsane_vbox_advanced);
  gtk_widget_show(xsane_vbox_advanced);

  /* add vendor's logo */
  xsane_vendor_pixbuf_new(gtk_widget_get_window(xsane.advanced_options_dialog), xsane_vbox_advanced);

  /* create  a subwindow so the advanced dialog keeps its position on rebuilds: */
  xsane.advanced_window = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(xsane.advanced_window), FALSE);
  gtk_box_pack_start(GTK_BOX(xsane_vbox_advanced), xsane.advanced_window, TRUE, TRUE, 0);
  gtk_widget_show(xsane.advanced_window);


  /* fill in dialog structure */

  xsane.dev_name = strdup(devname);
  xsane.element  = malloc(xsane.num_elements * sizeof(xsane.element[0]));
  memset(xsane.element, 0, xsane.num_elements * sizeof(xsane.element[0]));


  /* realize xsane main dialog */
  /* normally a realize should be ok, but then
     the default size of the scrollwed window is ignored
     so we use a widget_show in that case */

  if (xsane.main_window_fixed)
  {
    gtk_widget_realize(xsane.dialog);
  }
  else
  {
    gtk_widget_show(xsane.dialog); 
    /* the disadavantage of this is that the main window does
       not have the focus when every window is shown */
  }


#ifdef GTK3_TODO
  /* define tooltips colors */

  colormap = gdk_drawable_get_colormap(gtk_widget_get_window(xsane.dialog));

  /* use black as foreground: */
  xsane.tooltips_fg.red   = 0;
  xsane.tooltips_fg.green = 0;
  xsane.tooltips_fg.blue  = 0;
  gdk_color_alloc(colormap, &xsane.tooltips_fg);

  /* postit yellow (khaki) as background: */
  xsane.tooltips_bg.red   = 61669;
  xsane.tooltips_bg.green = 59113;
  xsane.tooltips_bg.blue  = 35979;
  gdk_color_alloc(colormap, &xsane.tooltips_bg);

  current_style = gtk_style_copy(gtk_widget_get_style(xsane.tooltips->tip_window));
  current_style->bg[GTK_STATE_NORMAL] = xsane.tooltips_bg;
  current_style->fg[GTK_STATE_NORMAL] = xsane.tooltips_fg;
  gtk_widget_set_style(xsane.tooltips->tip_window, current_style);  
#endif
  xsane_back_gtk_set_tooltips(preferences.tooltips_enabled);


  /* create histogram dialog and set colors */
  xsane_create_histogram_dialog(xsane.device_text); /* create the histogram dialog */

#ifdef HAVE_WORKING_GTK_GAMMACURVE
  /* create gamma dialog and set colors */
  xsane_create_gamma_dialog(xsane.device_text); /* create the free gamma curve dialog */
#endif

  /* create batch_scan dialog */
  xsane_create_batch_scan_dialog(xsane.device_text);


  /* create the progress bar / info box, scan and cancel button */
  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_end(GTK_BOX(xsane_window), hbox, FALSE, FALSE, 8);
  gtk_widget_show(hbox);

  table = gtk_table_new(2, 2, FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), table, TRUE, TRUE, 8);
  gtk_widget_show(table);

  gtk_table_set_row_spacings(GTK_TABLE(table), 6);
  gtk_table_set_col_spacings(GTK_TABLE(table), 6);


  /* Info frame */
  frame = gtk_frame_new(0);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_IN);
  gtk_widget_show(frame);
  infobox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(infobox), FALSE);
  gtk_container_add(GTK_CONTAINER(frame), infobox);
  gtk_widget_show(infobox);
  xsane.info_label = gtk_label_new(TEXT_INFO_BOX);
  gtk_box_pack_start(GTK_BOX(infobox), xsane.info_label, TRUE, TRUE, 2);
  gtk_widget_show(xsane.info_label);
  gtk_table_attach_defaults(GTK_TABLE(table), frame, 0, 1, 0, 1);


  /* progress bar */
  xsane.progress_bar = (GtkProgressBar *) gtk_progress_bar_new();
  gtk_progress_bar_set_show_text(xsane.progress_bar, TRUE);
  gtk_progress_bar_set_text(xsane.progress_bar, "");
  gtk_widget_show(GTK_WIDGET(xsane.progress_bar));
  gtk_table_attach_defaults(GTK_TABLE(table), GTK_WIDGET(xsane.progress_bar), 0, 1, 1, 2);


  /* The Scan button */
  button = gtk_button_new_with_label(BUTTON_SCAN);
  xsane_back_gtk_set_tooltip(button, DESC_SCAN_START);
  gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_Return, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_scan_callback), NULL);
  gtk_widget_show(button);
  xsane.start_button = G_OBJECT(button);
  gtk_table_attach_defaults(GTK_TABLE(table), button, 1, 2, 0, 1);


  /* The Cancel button */
  button = gtk_button_new_with_mnemonic(dgettext( "gtk30", "_Cancel"));
  xsane_back_gtk_set_tooltip(button, DESC_SCAN_CANCEL);
  gtk_widget_add_accelerator(button, "clicked", xsane.accelerator_group, GDK_KEY_Escape, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
  gtk_widget_show(button);
  gtk_widget_set_sensitive(GTK_WIDGET(button), FALSE); 
  xsane.cancel_button = G_OBJECT(button);
  gtk_table_attach_defaults(GTK_TABLE(table), button, 1, 2, 1, 2);


  /* create backend dependend options */
  xsane_panel_build();


  /* create preview dialog */
  xsane.preview = preview_new();
  g_signal_connect(G_OBJECT(xsane.preview->top), "delete_event", G_CALLBACK(xsane_preview_window_destroyed), NULL);

  xsane_device_preferences_restore();	/* restore device-settings */
  xsane_set_modus_defaults();
  xsane_update_param(0);
  xsane_update_gamma_curve(TRUE);

  gtk_widget_realize(xsane.standard_options_dialog); /* is needed for saving window geometry */
  gtk_widget_realize(xsane.advanced_options_dialog);

  if (preferences.show_standard_options)
  {
    gtk_widget_show(xsane.standard_options_dialog);
  }

  if (preferences.show_advanced_options)
  {
    gtk_widget_show(xsane.advanced_options_dialog);
  }

  if (preferences.show_batch_scan)
  {
    gtk_widget_show(xsane.batch_scan_dialog);
  }

  gtk_widget_show(xsane.dialog); /* call as last so focus is on it */

  while (gtk_events_pending())
  {
    gtk_main_iteration();
  }

  xsane_update_sliders();

  if (xsane.show_preview)
  {
    gtk_widget_show(xsane.preview->top);
  }
  else
  {
    gtk_widget_hide(xsane.preview->top);
  }
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(xsane.show_preview_widget), xsane.show_preview);

  xsane_define_maximum_output_size(); /* draw maximum output frame in preview window if necessary */
  xsane_refresh_dialog();
  xsane_set_all_resolutions(); /* make sure resolution, resolution_x and resolution_y are up to date */

  if (xsane.batch_scan_load_default_list)
  {
   char filename[PATH_MAX];

    DBG(DBG_proc, "batch_scan:load default list\n");
    xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", "batch-lists", 0, "default", ".xbl", XSANE_PATH_LOCAL_SANE);
    xsane_batch_scan_load_list_from_file(filename);

    xsane.batch_scan_load_default_list = 0; /* mark list is loaded, we only want to load the list at program startup */
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_choose_dialog_ok_callback(void)
{
  DBG(DBG_proc, "xsane_choose_dialog_ok_callback\n");

  g_signal_handlers_disconnect_by_func(G_OBJECT(xsane.choose_device_dialog), G_CALLBACK(xsane_exit), 0);
  gtk_widget_destroy(xsane.choose_device_dialog);
  xsane_device_dialog();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_select_device_by_key_callback(GtkWidget * widget, gpointer data)
{
  DBG(DBG_proc, "xsane_select_device_by_key_callback\n");

  xsane.selected_dev = GPOINTER_TO_INT(data);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_select_device_by_mouse_callback(GtkWidget * widget, GdkEventButton *event, gpointer data)
{
  DBG(DBG_proc, "xsane_select_device_by_mouse_callback\n");

  xsane.selected_dev = GPOINTER_TO_INT(data);
  if (event->type == GDK_2BUTTON_PRESS && event->button == 1)
  {
    xsane_choose_dialog_ok_callback();
  }

 return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_choose_device(void)
{
 GtkWidget *main_vbox, *vbox, *hbox, *button_box, *button, *device_frame, *device_vbox, *label;
 GdkPixbuf *pixbuf;
 GSList *owner;
 GtkAccelGroup *device_selection_accelerator_group;
 char buf[TEXTBUFSIZE];
 char vendor[12];
 char model[17];
 char type[20];
 char filename[PATH_MAX];
 const char *xsane_default_device = NULL;

#define TEXT_NO_VENDOR "no vendor\0"
#define TEXT_NO_MODEL  "no model\0"
#define TEXT_NO_TYPE   "no type\0"

  DBG(DBG_proc, "xsane_choose_device\n");

  xsane_default_device = getenv(XSANE_DEFAULT_DEVICE);
  if (xsane_default_device)
  {
    for (int ndevs = 0; xsane.devlist[ndevs]; ++ndevs)
    {
      if (!strncmp(xsane.devlist[ndevs]->name, xsane_default_device, strlen(xsane_default_device)))
      {
        xsane.selected_dev = ndevs;
        break; 
      }
    }
  }

  xsane.choose_device_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(xsane.choose_device_dialog), GTK_WIN_POS_CENTER);
  gtk_window_set_resizable(GTK_WINDOW(xsane.choose_device_dialog), FALSE);
  g_signal_connect(G_OBJECT(xsane.choose_device_dialog), "destroy", G_CALLBACK(xsane_exit), NULL);
  snprintf(buf, sizeof(buf), "%s %s %s", xsane.prog_name, XSANE_VERSION, WINDOW_DEVICE_SELECTION);
  gtk_window_set_title(GTK_WINDOW(xsane.choose_device_dialog), buf);

  device_selection_accelerator_group = gtk_accel_group_new(); /* do we have to delete it when dialog is closed ? */
  gtk_window_add_accel_group(GTK_WINDOW(xsane.choose_device_dialog), device_selection_accelerator_group); 

  main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
  gtk_box_set_homogeneous(GTK_BOX(main_vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 12);
  gtk_container_add(GTK_CONTAINER(xsane.choose_device_dialog), main_vbox);
  gtk_widget_show(main_vbox);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(vbox), 0);
  gtk_box_pack_start(GTK_BOX(main_vbox), vbox, TRUE, TRUE, 0);
  gtk_widget_show(vbox);

  /* xsane logo */
  gtk_widget_realize(xsane.choose_device_dialog);

  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", 0, "xsane-logo", 0, ".xpm", XSANE_PATH_SYSTEM);
  pixbuf = gdk_pixbuf_new_from_file(filename, NULL);
  if (pixbuf)
  {
    GtkWidget *pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(vbox), pixmapwidget, FALSE, FALSE, 0);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);
  }

  xsane_set_window_icon(xsane.choose_device_dialog, 0);

  snprintf(buf, sizeof(buf), "%s %s\n", XSANE_COPYRIGHT_SIGN, XSANE_COPYRIGHT_TXT);
  label = gtk_label_new(buf);
  gtk_widget_show(label);
  gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);


  /* list the drivers with radiobuttons */
  device_frame = gtk_frame_new(TEXT_AVAILABLE_DEVICES);
  gtk_container_set_border_width(GTK_CONTAINER(device_frame), 0);
  gtk_box_pack_start(GTK_BOX(vbox), device_frame, FALSE, FALSE, 0);
  gtk_widget_show(device_frame);

  device_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(device_vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(device_vbox), 6);
  gtk_container_add(GTK_CONTAINER(device_frame), device_vbox);

  owner = 0;
  for (int i = 0; i < xsane.num_of_devs; i++)
  {
    const SANE_Device *adev = xsane.devlist[i];

    if (adev->vendor)
    {
      strncpy(vendor, adev->vendor, sizeof(vendor)-1);
    }
    else
    {
      strncpy(vendor, TEXT_NO_VENDOR, sizeof(vendor)-1);
    }

    vendor[sizeof(vendor)-1] = 0;
    for (size_t j = strlen(vendor); j < sizeof(vendor)-1; j++)
    {
      vendor[j] = ' ';
    }

    if (adev->model)
    {
      strncpy(model, adev->model, sizeof(model)-1);
    }
    else
    {
      strncpy(model, TEXT_NO_MODEL, sizeof(model)-1);
    }

    model[sizeof(model)-1] = 0;
    for (size_t j = strlen(model); j < sizeof(model)-1; j++)
    {
      model[j] = ' ';
    }

    if (adev->type)
    {
      strncpy(type, _(adev->type), sizeof(type)-1); /* allow translation of device type */
    }
    else
    {
      strncpy(type, TEXT_NO_TYPE, sizeof(type)-1);
    }

    type[sizeof(type)-1] = 0;
    for (size_t j = strlen(type); j < sizeof(type)-1; j++)
    {
      type[j] = ' ';
    }

    snprintf(buf, sizeof(buf), "%s %s %s [%s]", vendor, model, type, adev->name);
    button = gtk_radio_button_new_with_label(owner, (char *) buf);

    if (i<12)
    {
      gtk_widget_add_accelerator(button, "clicked", device_selection_accelerator_group, (guint) (GDK_KEY_F1+i), 0, DEF_GTK_ACCEL_LOCKED);
    }

    g_signal_connect(G_OBJECT(button), "button_press_event", G_CALLBACK(xsane_select_device_by_mouse_callback), GINT_TO_POINTER(i));
    g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_select_device_by_key_callback), GINT_TO_POINTER(i));
    gtk_box_pack_start(GTK_BOX(device_vbox), button, TRUE, TRUE, 0);
    gtk_widget_show(button);
    owner = gtk_radio_button_get_group(GTK_RADIO_BUTTON(button));;

    if (i == xsane.selected_dev)
    {
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (button), TRUE);
    }
  }
  gtk_widget_show(device_vbox);


  /* The bottom row of buttons */
  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_end(GTK_BOX(main_vbox), hbox, FALSE, FALSE, 0);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 0);
  gtk_widget_show(hbox);

  button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(button_box), TRUE);
  gtk_box_pack_end(GTK_BOX(hbox), button_box, FALSE, FALSE, 0);
  gtk_widget_show(button_box);

  /* The Cancel button */
  button = gtk_button_new_with_mnemonic(dgettext( "gtk30", "_Cancel"));
  gtk_widget_add_accelerator(button, "clicked", device_selection_accelerator_group, GDK_KEY_Escape, 0, DEF_GTK_ACCEL_LOCKED);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_exit), NULL);
  gtk_box_pack_start(GTK_BOX(button_box), button, TRUE, TRUE, 6);
  gtk_widget_show(button);

  /* The OK button */
  button = gtk_button_new_with_mnemonic(dgettext( "gtk30", "_OK"));
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_choose_dialog_ok_callback), NULL);
  gtk_box_pack_start(GTK_BOX(button_box), button, TRUE, TRUE, 0);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  gtk_widget_show(xsane.choose_device_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_usage(void)
{
  g_print("XSane %s %s\n", TEXT_VERSION, XSANE_VERSION);
  g_print("%s %s\n\n", XSANE_COPYRIGHT_SIGN, XSANE_COPYRIGHT_TXT);
  g_print("%s %s %s\n\n", TEXT_USAGE, xsane.prog_name, TEXT_USAGE_OPTIONS);
  g_print("%s\n\n", TEXT_HELP);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_init(int argc, char **argv)
/* returns 0 - if ok
           1 - if license was not accepted
           2 - if cancelled because xsane was started as root
           3 - if wrong sane major version was found */
{
 GtkWidget *device_scanning_dialog;
 GtkWidget *main_vbox, *hbox;
 GtkWidget *pixmapwidget;
 GtkWidget *label;
 GtkWidget *frame;
 GdkPixbuf *pixbuf;
 struct stat st;
 char filename[PATH_MAX];
 char buf[TEXTBUFSIZE];

  DBG(DBG_proc, "xsane_init\n");

  gtk_init(&argc, &argv);
  setlocale(LC_NUMERIC, "");

#ifdef HAVE_ANY_GIMP
  gtk_rc_parse(gimp_gtkrc());

  gegl_init(&argc, &argv);
#endif

  /* before we open any windows we have to read the style file */
  xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", 0, "xsane-style", 0, ".rc", XSANE_PATH_LOCAL_SANE);
  if (stat(filename, &st) >= 0)
  {
    DBG(DBG_info, "loading %s\n", filename);
    gtk_rc_parse(filename);
  }
  else /* no local xsane-style.rc, look for system file */
  {
    xsane_back_gtk_make_path(sizeof(filename), filename, "xsane", 0, "xsane-style", 0, ".rc", XSANE_PATH_SYSTEM);
    if (stat(filename, &st) >= 0)
    {
      DBG(DBG_info, "loading %s\n", filename);
      gtk_rc_parse(filename);
    }
  }

  if (argc > 1)
  {
    int ch;

    while((ch = getopt_long(argc, argv, "cd:efghlmnpr:svFN:RV", long_options, 0)) != EOF)
    {
      switch(ch)
      {
        case 'g': /* This options is set when xsane is called from the */
                  /* GIMP. If xsane is compiled without GIMP support */
                  /* then you get the error message when GIMP does */
                  /* query or tries to start the xsane plugin! */
#ifndef HAVE_ANY_GIMP
          g_print("%s: %s\n", argv[0], ERR_GIMP_SUPPORT_MISSING);
          exit(0);
#endif
         break;

        case 'v': /* --version */
          g_print("%s-%s %s %s\n", xsane.prog_name, XSANE_VERSION, XSANE_COPYRIGHT_SIGN, XSANE_COPYRIGHT_TXT);
          g_print("  %s %s\n", TEXT_EMAIL_ADR, XSANE_EMAIL_ADR);
          g_print("  %s %s\n", TEXT_PACKAGE, XSANE_PACKAGE_VERSION);
          g_print("  %s%d.%d.%d\n", TEXT_GTK_VERSION, GTK_MAJOR_VERSION, GTK_MINOR_VERSION, GTK_MICRO_VERSION);
#ifdef HAVE_LIBLCMS
          g_print("  %s\n", TEXT_WITH_CMS_FUNCTION);
#endif
#ifdef HAVE_ANY_GIMP
          g_print("  %s, %s%s\n", TEXT_WITH_GIMP_SUPPORT, TEXT_GIMP_VERSION, GIMP_VERSION);
#else
          g_print("  %s\n", TEXT_WITHOUT_GIMP_SUPPORT);
#endif

          g_print("  %s ", TEXT_OUTPUT_FORMATS);

#ifdef HAVE_LIBJPEG
          g_print("jpeg, ");
#endif

#ifdef HAVE_LIBZ
          g_print("pdf(compr.), ");
#else
          g_print("pdf, ");
#endif

#ifdef HAVE_LIBPNG
#ifdef HAVE_LIBZ
          g_print("png, ");
#endif
#endif

          g_print("pnm, ");
#ifdef HAVE_LIBZ
          g_print("ps(compr.)");
#else
          g_print("ps");
#endif

#ifdef SUPPORT_RGBA
          g_print(", rgba");
#endif

#ifdef HAVE_LIBTIFF
          g_print(", tiff");
#endif

          g_print(", txt");

          g_print("\n");
          exit(0);
         break;

        case 'l': /* --license */
          g_print("%s-%s %s %s\n\n", xsane.prog_name, XSANE_VERSION, XSANE_COPYRIGHT_SIGN, XSANE_COPYRIGHT_TXT);
          g_print("%s\n", TEXT_GPL);
          exit(0);
         break;

        case 'd': /* --device-settings */
          xsane.device_set_filename = strdup(optarg);
         break;

        case 'r': /* --xsane-rc */
          xsane.xsane_rc_set_filename = strdup(optarg);
         break;

        case 'V': /* --viewer, default */
          xsane.xsane_mode = XSANE_VIEWER;
         break;

        case 's': /* --save */
          xsane.xsane_mode = XSANE_SAVE;
         break;

        case 'c': /* --copy */
          xsane.xsane_mode = XSANE_COPY;
         break;

        case 'f': /* --fax */
          xsane.xsane_mode = XSANE_FAX;
         break;

        case 'm': /* --multipage */
          xsane.xsane_mode = XSANE_MULTIPAGE;
         break;

        case 'e': /* --email */
          xsane.xsane_mode = XSANE_EMAIL;
         break;

        case 'n': /* --No-mode-selection */
           xsane.mode_selection = 0;
         break;

        case 'F': /* --Fixed */
           xsane.main_window_fixed = 1;
         break;

        case 'R': /* --Resizable */
           xsane.main_window_fixed = 0;
         break;

        case 'N': /* --No-filenameselection filename */
           xsane.force_filename = TRUE;
           xsane.external_filename  = strdup(optarg);
         break;

        case 'p': /* --print-filenames */
           xsane.print_filenames = TRUE;
         break;

        case 'h': /* --help */
        default:
          xsane_usage();
          exit(0);
      }
    }
  }

  /* if no xsane_rc filename is given on commandline then use "xsane.rc" */
 
  if (!xsane.xsane_rc_set_filename)
  {
    xsane.xsane_rc_set_filename = strdup("xsane"); /* ".rc" is appended later */
  }


  if (xsane_pref_restore()) /* restore preferences, returns TRUE if license is not accpted yet */
  {
    if (xsane_display_eula(1)) /* show license and ask for accept/not accept */
    {
      DBG(DBG_info, "user did not accept eula, we abort\n");
      return 1; /* User did not accept eula */
    }
    else /* User did accept eula */
    {
      xsane_pref_save();
    }
  }

  xsane_pref_restore_media();

#ifndef HAVE_OS2_H
  if (!getuid()) /* root ? */
  {
    if (xsane_back_gtk_decision(ERR_HEADER_WARNING, warning_xpm, WARN_XSANE_AS_ROOT,
        BUTTON_CANCEL, BUTTON_CONT_AT_OWN_RISK, TRUE /* wait */) == TRUE)
    {
      return 2; /* User selected CANCEL */
    } 
  }
#endif

  sane_init(&xsane.sane_backend_versioncode, (void *) xsane_authorization_callback);

  if (SANE_VERSION_MAJOR(xsane.sane_backend_versioncode) != SANE_V_MAJOR)
  {
    DBG(DBG_error0, "\n\n"
                    "%s %s:\n"
                    "  %s\n"
                    "  %s %d\n"
                    "  %s %d\n"
                    "%s\n\n",
                    xsane.prog_name, ERR_ERROR,
                    ERR_MAJOR_VERSION_NR_CONFLICT,
                    ERR_XSANE_MAJOR_VERSION, SANE_V_MAJOR,
                    ERR_BACKEND_MAJOR_VERSION, SANE_VERSION_MAJOR(xsane.sane_backend_versioncode),
                    ERR_PROGRAM_ABORTED);
    return 3;
  }

  device_scanning_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(device_scanning_dialog), GTK_WIN_POS_CENTER);
  gtk_window_set_resizable(GTK_WINDOW(device_scanning_dialog), FALSE);
/*
  gtk_window_set_deletable(GTK_WINDOW(device_scanning_dialog), FALSE);
*/
  snprintf(buf, sizeof(buf), "%s %s", xsane.prog_name, XSANE_VERSION);
  gtk_window_set_title(GTK_WINDOW(device_scanning_dialog), buf);
  g_signal_connect(G_OBJECT(device_scanning_dialog), "delete_event", G_CALLBACK(xsane_quit), NULL);

  xsane_set_window_icon(device_scanning_dialog, 0);

  frame = gtk_frame_new(NULL);
  gtk_container_set_border_width(GTK_CONTAINER(frame), 10);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_container_add(GTK_CONTAINER(device_scanning_dialog), frame);
  gtk_widget_show(frame);

  main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(main_vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 20);
  gtk_container_add(GTK_CONTAINER(frame), main_vbox);
  gtk_widget_show(main_vbox);

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(main_vbox), hbox, FALSE, FALSE, 2);
  gtk_widget_show(hbox);

  /* add device icon */
  pixbuf = gdk_pixbuf_new_from_xpm_data(device_xpm);
  pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
  gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 10);
  gtk_widget_show(pixmapwidget);
  g_object_unref(pixbuf);

  /* add text */
  snprintf(buf, sizeof(buf), "  %s  ", TEXT_SCANNING_DEVICES);
  label = gtk_label_new(buf);
  gtk_box_pack_start(GTK_BOX(hbox), label, FALSE, FALSE, 2);
  gtk_widget_show(label);
  
  gtk_widget_show(device_scanning_dialog);

  /* wait 100 ms to make sure window is displayed */
  usleep(100000); /* this makes sure that the text "scanning for devices" is displayed */

  while (gtk_events_pending())
  {
    gtk_main_iteration();
  }

  xsane_widget_test_uposition(device_scanning_dialog);

  /* wait 100 ms to make sure window is displayed */
  usleep(100000); /* this makes sure that the text "scanning for devices" is displayed */

  while (gtk_events_pending())
  {
    gtk_main_iteration();
  }

  sane_get_devices(&xsane.devlist, SANE_FALSE /* local and network devices */);


  gtk_widget_destroy(device_scanning_dialog);

  while (gtk_events_pending())
  {
    gtk_main_iteration();
  }

  /* if devicename is given try to identify it, if not found, open device list */
  if (optind < argc) 
  {
   int ndevs;

    for (ndevs = 0; xsane.devlist[ndevs]; ++ndevs)
    {
      if (!strncmp(xsane.devlist[ndevs]->name, argv[argc - 1], strlen(argv[argc - 1])))
      {
        xsane.selected_dev = ndevs;
        break; 
      }
    }

    if ((xsane.selected_dev < 0) && (argc > 1))
    {
     static SANE_Device dev;
     static const SANE_Device *device_list[] = { &dev, 0 };

      memset(&dev, 0, sizeof(dev));
      dev.name   = argv[argc - 1];
      dev.vendor = TEXT_UNKNOWN;
      dev.type   = TEXT_UNKNOWN;
      dev.model  = TEXT_UNKNOWN;

      xsane.devlist = device_list;
      xsane.selected_dev = 0;
    }
  }

 return 0; /* everything is ok */
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_help_no_devices(void)
{
 char buf[1024];

  snprintf(buf, sizeof(buf), "%s\n\n%s", ERR_NO_DEVICES, HELP_NO_DEVICES);
  xsane_back_gtk_decision(WINDOW_NO_DEVICES, no_device_xpm, buf, BUTTON_CLOSE, NULL, TRUE);
}


/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_event_handler(GdkEvent *event, void *user_data) {
  if (!xsane_medium_context_menu_callback(event)&&
      !preview_preset_area_context_menu_callback(event)) {
    gtk_main_do_event(event);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_interface(int argc, char **argv)
{
 struct SIGACTION act;

  DBG(DBG_proc, "xsane_interface\n");

  xsane.info_label = NULL;

  if (xsane_init(argc, argv)) /* initialize xsane variables if command line option is given, set xsane.selected_dev */
  {
    return; /* we have to abort (license not accepted, aborted because xsane runs as root) */
  }

  for (xsane.num_of_devs = 0; xsane.devlist[xsane.num_of_devs]; ++xsane.num_of_devs); /* count available devices */

  if (xsane.selected_dev >= 0) /* device name is given on cammand line */
  {
    xsane_device_dialog(); /* open device xsane.selected_dev */
  }
  else /* no device name given on command line */
  {
    if (xsane.num_of_devs > 0) /* devices available */
    {
      xsane.selected_dev = 0;
      if (xsane.num_of_devs == 1)
      {
        xsane_device_dialog(); /* open device xsane.selected_dev */
      }
      else
      {
        xsane_choose_device(); /* open device selection window and get device */
      }
    }
    else /* xsane.num_of_devs == 0, no devices available */
    {
     char buf[TEXTBUFSIZE];

      snprintf(buf, sizeof(buf), "%s\n", ERR_NO_DEVICES);

      if (xsane_back_gtk_decision(WINDOW_NO_DEVICES, no_device_xpm, buf, BUTTON_HELP, BUTTON_CLOSE, TRUE))
      {
        xsane_help_no_devices();
      }
      xsane_exit();
    }
  }

  /* define SIGTERM, SIGINT, SIGHUP-handler to make sure that e.g. all temporary files are deleted */
  /* when xsane gets such a signal */
  memset(&act, 0, sizeof(act));
  act.sa_handler = xsane_quit_handler;
  sigaction(SIGTERM, &act, 0);
  sigaction(SIGINT,  &act, 0);
  sigaction(SIGHUP,  &act, 0);

  /* add a signal handler that cleans up zombie child processes */
  memset(&act, 0, sizeof(act));
  act.sa_handler = xsane_sigchld_handler;
  sigaction(SIGCHLD, &act, 0);

  gdk_event_handler_set(&xsane_event_handler, NULL, NULL);
  gtk_main();
  sane_exit();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
  DBG_init();

  DBG(DBG_error, "This is xsane version %s\n", XSANE_VERSION);

  memset(&xsane, 0, sizeof(xsane)); /* set all values in xsane to 0 */

  umask(XSANE_DEFAULT_UMASK); /* define permissions of new files */ 

  xsane.selected_dev        = -1;	/* no selected device */

  xsane.sensitivity         = TRUE;

  xsane.main_window_fixed   = -1; /* no command line option given, use preferences or fixed */

  xsane.mode                = XSANE_STANDALONE;
  xsane.xsane_mode          = -1;
  xsane.lineart_mode        = XSANE_LINEART_STANDARD;
  xsane.xsane_output_format = XSANE_PNM;
  xsane.mode_selection      = 1; /* enable selection of xsane mode */

  xsane.input_active        = FALSE; /* no input */

  xsane.histogram_lines  = 1;

  xsane.zoom             = 1.0;
  xsane.resolution       = 72.0;
  xsane.resolution_x     = 72.0;
  xsane.resolution_y     = 72.0;
  xsane.copy_number      = 1;

  xsane.medium_shadow_gray     = 0.0;
  xsane.medium_shadow_red      = 0.0;
  xsane.medium_shadow_green    = 0.0;
  xsane.medium_shadow_blue     = 0.0;
  xsane.medium_highlight_gray  = 100.0;
  xsane.medium_highlight_red   = 100.0;
  xsane.medium_highlight_green = 100.0;
  xsane.medium_highlight_blue  = 100.0;
  xsane.medium_gamma_gray      = 1.0;
  xsane.medium_gamma_red       = 1.0;
  xsane.medium_gamma_green     = 1.0;
  xsane.medium_gamma_blue      = 1.0;
  xsane.medium_negative        = 0;
  xsane.medium_changed         = FALSE;

  xsane.brightness_min    = XSANE_BRIGHTNESS_MIN;
  xsane.brightness_max    = XSANE_BRIGHTNESS_MAX;
  xsane.contrast_gray_min = XSANE_CONTRAST_GRAY_MIN;
  xsane.contrast_min      = XSANE_CONTRAST_MIN;
  xsane.contrast_max      = XSANE_CONTRAST_MAX;

  xsane.gamma            = 1.0;
  xsane.gamma_red        = 1.0;
  xsane.gamma_green      = 1.0;
  xsane.gamma_blue       = 1.0;
  xsane.brightness       = 0.0;
  xsane.brightness_red   = 0.0;
  xsane.brightness_green = 0.0;
  xsane.brightness_blue  = 0.0;
  xsane.contrast         = 0.0;
  xsane.contrast_red     = 0.0;
  xsane.contrast_green   = 0.0;
  xsane.contrast_blue    = 0.0;
  xsane.threshold        = 50.0;

  xsane.slider_gray.value[2]  = 100.0;
  xsane.slider_gray.value[1]  = 50.0;
  xsane.slider_gray.value[0]  = 0.0;
  xsane.slider_red.value[2]   = 100.0;
  xsane.slider_red.value[1]   = 50.0;
  xsane.slider_red.value[0]   = 0.0;
  xsane.slider_green.value[2] = 100.0;
  xsane.slider_green.value[1] = 50.0;
  xsane.slider_green.value[0] = 0.0;
  xsane.slider_blue.value[2]  = 100.0;
  xsane.slider_blue.value[1]  = 50.0;
  xsane.slider_blue.value[0]  = 0.0;

  xsane.auto_white       = 100.0;
  xsane.auto_gray        = 50.0;
  xsane.auto_black       = 0.0;

  xsane.histogram_red    = 1;
  xsane.histogram_green  = 1;
  xsane.histogram_blue   = 1;
  xsane.histogram_int    = 1;
  xsane.histogram_log    = 1;

  xsane.xsane_channels          = -1; /* unused value to make sure that change of this vlaue is detected */
  xsane.scanner_gamma_color     = FALSE;
  xsane.scanner_gamma_gray      = FALSE;
  xsane.enhancement_rgb_default = TRUE;

  xsane.enable_color_management    = FALSE;

  xsane.adf_page_counter = 0;
  xsane.print_filenames  = FALSE;
  xsane.force_filename   = FALSE;

  xsane.batch_scan_load_default_list = TRUE; /* load default batch scan list at program startup */

  xsane.prog_name = strrchr(argv[0], '/');
  if (xsane.prog_name)
  {
    ++xsane.prog_name;
  }
  else
  {
    xsane.prog_name = argv[0];
  }

  if (!pipe(xsane.ipc_pipefd)) /* success */
  {
    DBG(DBG_info, "created ipc_pipefd for inter progress communication\n");
#ifndef BUGGY_GDK_INPUT_EXCEPTION
    GIOChannel *channel  = g_io_channel_unix_new(xsane.ipc_pipefd[0]);
    g_io_add_watch(channel, G_IO_IN | G_IO_HUP | G_IO_ERR | G_IO_PRI, xsane_back_gtk_ipc_dialog_callback, NULL);
    g_io_channel_unref(channel);
#endif
  }
  else
  {
    DBG(DBG_info, "could not create pipe for inter progress communication\n");
    xsane.ipc_pipefd[0] = 0;
    xsane.ipc_pipefd[1] = 0;
  }

#if 0
  bindtextdomain(PACKAGE, STRINGIFY(LOCALEDIR));
  textdomain(PACKAGE);         
  bind_textdomain_codeset(PACKAGE, "UTF-8");
#else
  DBG(DBG_info, "Setting xsane translation table with localedir: %s\n", STRINGIFY(LOCALEDIR));
  bindtextdomain(xsane.prog_name, STRINGIFY(LOCALEDIR));
  textdomain(xsane.prog_name);
  bind_textdomain_codeset(xsane.prog_name, "UTF-8");
#endif

#ifdef HAVE_ANY_GIMP
  {
    GPrintFunc old_print_func;
    GPrintFunc old_printerr_func;
    int result;

    /* Temporarily install a print function that discards all output.
       This is to avoid annoying "you must run this program under
       gimp" messages when xsane gets invoked in stand-alone
       mode.  */
    old_print_func    = g_set_print_handler((GPrintFunc) null_print_func);
    old_printerr_func = g_set_printerr_handler((GPrintFunc) null_print_func);

#ifdef _WIN32 
    /* don`t know why, but win32 does need this */
    set_gimp_PLUG_IN_INFO_PTR(&PLUG_IN_INFO);
#endif

    /* gimp_main() returns 1 if xsane wasn't invoked by GIMP */
    result = gimp_main(&PLUG_IN_INFO, argc, argv);

#if 0
    /* this is the old version that seems to use the compatibility functions */
    g_set_message_handler(old_print_func);
    g_set_error_handler(old_printerr_func);
#else
    /* this is the new version that I think is the one that should be used */
    g_set_print_handler(old_print_func);
    g_set_printerr_handler(old_printerr_func);
#endif

    if (result)
    {
      xsane_interface(argc, argv);
    }
  }
#else
  xsane_interface(argc, argv);
#endif
  return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_list_all_scanner_parameters(FILE* output_file)
{
  int opt_counter;
  sane_control_option(xsane.dev, 0, SANE_ACTION_GET_VALUE, &opt_counter, NULL);

  fprintf(output_file, "Number of options: %d\n", opt_counter);

  int option_index;
  for(option_index=0; option_index<opt_counter; option_index++)
  {
    const SANE_Option_Descriptor *opt = sane_get_option_descriptor(xsane.dev, option_index);

    fprintf(
        output_file,
        "#%d:\n"
        "\tname: %s\n"
        "\ttitle: %s\n"
        "\tdesc: %s\n",
        option_index,
        opt->name,
        opt->title,
        opt->desc);

    char const* type;
    switch(opt->type)
    {
    case SANE_TYPE_BOOL :
      type = "bool"; break;
    case SANE_TYPE_INT :
      type = "int"; break;
    case SANE_TYPE_FIXED :
      type = "fixed"; break;
    case SANE_TYPE_STRING :
      type = "string"; break;
    case SANE_TYPE_BUTTON :
      type = "button"; break;
    case SANE_TYPE_GROUP :
      type = "group"; break;
    }
    fprintf(output_file, "\ttype: %s\n", type);

    char const* unit;
    switch(opt->unit)
    {
    case SANE_UNIT_NONE :
      unit = "none"; break;
    case SANE_UNIT_PIXEL :
      unit = "pixel"; break;
    case SANE_UNIT_BIT :
      unit = "bit"; break;
    case SANE_UNIT_MM :
      unit = "mm"; break;
    case SANE_UNIT_DPI :
      unit = "dpi"; break;
    case SANE_UNIT_PERCENT :
      unit = "percent"; break;
    case SANE_UNIT_MICROSECOND :
      unit = "microsecond"; break;
    }
    fprintf(output_file, "\tunit: %s\n", unit);

    fprintf(output_file, "\tsoft select: %s\n", opt->cap & SANE_CAP_SOFT_SELECT ? "yes" : "no");
    fprintf(output_file, "\thard select: %s\n", opt->cap & SANE_CAP_HARD_SELECT ? "yes" : "no");
    fprintf(output_file, "\tsoft detect: %s\n", opt->cap & SANE_CAP_SOFT_DETECT ? "yes" : "no");
    fprintf(output_file, "\temulated: %s\n", opt->cap & SANE_CAP_EMULATED ? "yes" : "no");
    fprintf(output_file, "\tautomatic: %s\n", opt->cap & SANE_CAP_AUTOMATIC ? "yes" : "no");
    fprintf(output_file, "\tinactive: %s\n", opt->cap & SANE_CAP_INACTIVE ? "yes" : "no");
    fprintf(output_file, "\tadvanced: %s\n", opt->cap & SANE_CAP_ADVANCED ? "yes" : "no");

    fprintf(output_file, "\tconstraints: ");
    switch(opt->constraint_type)
    {
    case SANE_CONSTRAINT_NONE :
      fprintf(output_file, "none");
      break;

    case SANE_CONSTRAINT_RANGE :
      fprintf(output_file, "range: ");
      switch(opt->type)
      {
      case SANE_TYPE_INT :
        fprintf(
            output_file,
            "min=%d, max=%d, quant=%d",
            opt->constraint.range->min, opt->constraint.range->max, opt->constraint.range->quant);
        break;

      case SANE_TYPE_FIXED :
        fprintf(
            output_file,
            "min=%lg, max=%lg, quant=%lg",
            SANE_UNFIX(opt->constraint.range->min),
            SANE_UNFIX(opt->constraint.range->max),
                SANE_UNFIX(opt->constraint.range->quant));
        break;

      default:
        fprintf(output_file, "wrong type of data");
      }
      break;

    case SANE_CONSTRAINT_WORD_LIST :
      fprintf(output_file, "word list: ");
      switch(opt->type)
      {
      case SANE_TYPE_INT :
      {
        SANE_Word const* values = opt->constraint.word_list;
        const int count = values[0];

        int index;
        for(index=1; index<=count; index++)
        {
          fprintf(output_file, "%d ", values[index]);
        }

        break;
      }

      case SANE_TYPE_FIXED :
      {
        SANE_Word const* values = opt->constraint.word_list;
        const int count = values[0];

        int index;
        for(index=1; index<=count; index++)
        {
          fprintf(output_file, "%lg ", SANE_UNFIX(values[index]));
        }

        break;
      }

      default:
        fprintf(output_file, "wrong type of data");
      }
      break;

    case SANE_CONSTRAINT_STRING_LIST :
      fprintf(output_file, "string list: ");
      SANE_String_Const const* strings = opt->constraint.string_list;
      while(*strings)
      {
        fprintf(output_file, "\"%s\"", *strings);
        strings++;
      }
      break;
    }
    fprintf(output_file, "\n");

    fprintf(output_file, "\tvalue: ");
    switch(opt->type)
    {
    case SANE_TYPE_BOOL :
    {
      SANE_Bool value;
      sane_control_option(xsane.dev, option_index, SANE_ACTION_GET_VALUE, &value, NULL);
      fprintf(output_file, "%s", value ? "true" : "false");
      break;
    }

    case SANE_TYPE_INT :
    {
      SANE_Int* values = malloc((size_t) opt->size);
      sane_control_option(xsane.dev, option_index, SANE_ACTION_GET_VALUE, values, NULL);
      int index;
      const int count = opt->size / (int) sizeof(SANE_Int);
      for(index=0; index<count; index++)
      {
        fprintf(output_file, "%d", values[index]);
      }
      free(values);
      break;
    }

    case SANE_TYPE_FIXED :
    {
      SANE_Fixed* values = malloc((size_t) opt->size);
      sane_control_option(xsane.dev, option_index, SANE_ACTION_GET_VALUE, values, NULL);
      int index;
      const int count = opt->size / (int) sizeof(SANE_Fixed);
      for(index=0; index<count; index++)
      {
        fprintf(output_file, "%lg", SANE_UNFIX(values[index]));
      }
      free(values);
      break;
    }

    case SANE_TYPE_STRING :
    {
      SANE_Char* string = malloc((size_t) opt->size);
      sane_control_option(xsane.dev, option_index, SANE_ACTION_GET_VALUE, string, NULL);
      fprintf(output_file, "%s", string);
      free(string);
      break;
    }

    case SANE_TYPE_BUTTON :
    case SANE_TYPE_GROUP :
      fprintf(output_file, "none");
    }
    fprintf(output_file, "\n");
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */
