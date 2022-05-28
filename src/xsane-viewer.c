/* xsane -- a graphical (X11, gtk) scanner-oriented SANE frontend
 
   xsane-viewer.c
 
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
#include "xsane-preferences.h"
#include "xsane-viewer.h"
#include "xsane-gamma.h"
#include "xsane-icons.h"
#include "xsane-save.h"
#include <gdk/gdkkeysyms.h>
#include <sys/wait.h>

#ifndef PATH_MAX
# define PATH_MAX       1024
#endif
 
/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_viewer_zoom[] = {9, 13, 18, 25, 35, 50, 71, 100, 141, 200, 282, 400 };

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_sensitivity(Viewer *v, int sensitivity);
static gint xsane_viewer_close_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_dialog_cancel(GtkWidget *window, gpointer data);
static void xsane_viewer_save_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_ocr_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_clone_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_despeckle_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_blur_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_scale_image(GtkWidget *window, gpointer data);
static void xsane_viewer_despeckle_image(GtkWidget *window, gpointer data);
static void xsane_viewer_blur_image(GtkWidget *window, gpointer data);
static void xsane_viewer_rotate(Viewer *v, guint rotation);
static void xsane_viewer_rotate90_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_rotate180_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_rotate270_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_mirror_x_callback(GtkWidget *window, gpointer data);
static void xsane_viewer_mirror_y_callback(GtkWidget *window, gpointer data);
static GtkWidget *xsane_viewer_file_build_menu(Viewer *v);
static GtkWidget *xsane_viewer_edit_build_menu(Viewer *v);
static GtkWidget *xsane_viewer_filters_build_menu(Viewer *v);
static int xsane_viewer_read_image(Viewer *v);

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_sensitivity(Viewer *v, int sensitivity)
{
  if (sensitivity)
  {
    v->block_actions = FALSE;
    gtk_widget_set_sensitive(GTK_WIDGET(v->file_menu), TRUE);
    gtk_widget_set_sensitive(GTK_WIDGET(v->button_box), TRUE);

    switch (v->allow_modification)
    {
      case VIEWER_NO_MODIFICATION:
        gtk_widget_set_sensitive(GTK_WIDGET(v->save_menu_item),       FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->ocr_menu_item),        FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->clone_menu_item),      FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->edit_menu),            FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->filters_menu),         FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_menu),        FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->color_management_menu), v->enable_color_management);

        gtk_widget_set_sensitive(GTK_WIDGET(v->save),                 FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->ocr),                  FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->clone),                FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->edit_button_box),      FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->filters_button_box),   FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_button_box),  FALSE);
       break;

      case VIEWER_NO_NAME_AND_SIZE_MODIFICATION:
        gtk_widget_set_sensitive(GTK_WIDGET(v->save_menu_item),       TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->ocr_menu_item),        FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->clone_menu_item),      FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->edit_menu),            TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->filters_menu),         TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_menu),        FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->color_management_menu), v->enable_color_management);

        gtk_widget_set_sensitive(GTK_WIDGET(v->save),                 TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->ocr),                  FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->clone),                FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->edit_button_box),      TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->filters_button_box),   TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_button_box),  FALSE);
       break;

      case VIEWER_NO_NAME_MODIFICATION:
        gtk_widget_set_sensitive(GTK_WIDGET(v->ocr_menu_item),   FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->clone_menu_item), FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->ocr),             FALSE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->clone),           FALSE);
        /* fall through */

      case VIEWER_FULL_MODIFICATION:
      default:
        gtk_widget_set_sensitive(GTK_WIDGET(v->save_menu_item),       TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->edit_menu),            TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->filters_menu),         TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_menu),        TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->color_management_menu), v->enable_color_management);

        gtk_widget_set_sensitive(GTK_WIDGET(v->save),                 TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->edit_button_box),      TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->filters_button_box),   TRUE);
        gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_button_box),  TRUE);
       break;
    }
  }
  else
  {
    v->block_actions = TRUE;
    gtk_widget_set_sensitive(GTK_WIDGET(v->file_menu),            FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(v->edit_menu),            FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(v->filters_menu),         FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(v->geometry_menu),        FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(v->color_management_menu),FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(v->button_box),           FALSE);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_viewer_close_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v, *list, **prev_list;

  DBG(DBG_proc, "xsane_viewer_close_callback\n");

  v = (Viewer*) g_object_get_data(G_OBJECT(widget), "Viewer");

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_close_callback: actions are blocked\n");
   return TRUE;
  }

  if (!v->image_saved)
  {
   char buf[TEXTBUFSIZE];

    snprintf(buf, sizeof(buf), WARN_VIEWER_IMAGE_NOT_SAVED);
    xsane_viewer_set_sensitivity(v, FALSE);
    if (xsane_back_gtk_decision(ERR_HEADER_WARNING, warning_xpm, buf, BUTTON_DO_NOT_CLOSE, BUTTON_DISCARD_IMAGE, TRUE /* wait */))
    {
      xsane_viewer_set_sensitivity(v, TRUE);
      return TRUE;
    } 
  }

  /* when no modification is allowed then we work with the original file */
  /* so we should not erase it */
  if (v->allow_modification != VIEWER_NO_MODIFICATION)
  {
    remove(v->filename);
  }

  if (v->undo_filename)
  {
    remove(v->undo_filename);
  }

  gtk_widget_destroy(v->top);


  list = xsane.viewer_list;
  prev_list = &xsane.viewer_list;

  while (list)
  {
    if (list == v)
    {
      DBG(DBG_info, "removing viewer from viewer list\n");
      *prev_list = list->next_viewer;
      break;
    }

    prev_list = &list->next_viewer;
    list = list->next_viewer;
  }

  if (v->active_dialog)
  {
    gtk_widget_destroy(v->active_dialog);
  }

  if (v->filename)
  {
    free(v->filename);
  }

  if (v->undo_filename)
  {
    free(v->undo_filename);
  }

  if (v->output_filename)
  {
    free(v->output_filename);
  }

  if (v->last_saved_filename)
  {
    free(v->last_saved_filename);
  }

  free(v);

 return TRUE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_dialog_cancel(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  xsane_viewer_set_sensitivity(v, TRUE);
  v->active_dialog = NULL;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_save_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;
 char outputfilename[BIGTEXTBUFSIZE]; // size: make C compiler happy
 char *inputfilename;
 char windowname[TEXTBUFSIZE];
 int output_format;
 int show_extra_widgets;
 char buf[TEXTBUFSIZE];

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_save_callback: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_save_callback\n");

  xsane_viewer_set_sensitivity(v, FALSE);

  if (v->output_filename)
  {
    strcpy(outputfilename, v->output_filename); // size is sufficient (>>PATH_MAX)
  }
  else
  {
    strcpy(outputfilename, preferences.filename); // size is sufficient (>>PATH_MAX)
  }

  if (v->allow_modification == VIEWER_FULL_MODIFICATION) /* it is allowed to rename the image */
  { 
    snprintf(windowname, sizeof(windowname), "%s %s %s", xsane.prog_name, WINDOW_VIEWER_OUTPUT_FILENAME, xsane.device_text);

    show_extra_widgets = XSANE_GET_FILENAME_SHOW_FILETYPE;
    if (v->cms_enable)
    {
      show_extra_widgets |= XSANE_GET_FILENAME_SHOW_CMS_FUNCTION;
    }
 
    umask((mode_t) preferences.directory_umask); /* define new file permissions */
    int abort = xsane_back_gtk_get_filename(windowname, outputfilename, sizeof(outputfilename), outputfilename, &v->selection_filetype, &v->cms_function, XSANE_FILE_CHOOSER_ACTION_SAVE, show_extra_widgets, XSANE_FILE_FILTER_ALL | XSANE_FILE_FILTER_IMAGES, XSANE_FILE_FILTER_IMAGES);
    umask(XSANE_DEFAULT_UMASK); /* define new file permissions */ 

    if (abort)
    {
      xsane_viewer_set_sensitivity(v, TRUE);
     return;
    }
  }

  if (v->output_filename)
  {
    free(v->output_filename);
  }

  v->output_filename = strdup(outputfilename);

#if 0
  /* to be removed */
  xsane_update_counter_in_filename(&v->output_filename, FALSE, 0, preferences.filename_counter_len); /* set correct counter length */
#endif


  if ((preferences.overwrite_warning) && (!v->keep_viewer_pnm_format))  /* test if filename already used when filename can be changed by user */
  {
   FILE *testfile;

    testfile = fopen(v->output_filename, "rb"); /* read binary (b for win32) */
    if (testfile) /* filename used: skip */
    {
     char err_buf[TEXTBUFSIZE];
 
      fclose(testfile);
      snprintf(err_buf, sizeof(err_buf), WARN_FILE_EXISTS, v->output_filename);
      if (xsane_back_gtk_decision(ERR_HEADER_WARNING, warning_xpm, err_buf, BUTTON_OVERWRITE, BUTTON_CANCEL, TRUE /* wait */) == FALSE)
      {
        xsane_viewer_set_sensitivity(v, TRUE);
       return;
      }
    }
  } 

  inputfilename = strdup(v->filename);

  output_format = xsane_identify_output_format(v->output_filename, v->selection_filetype, 0);

  if (((!v->allow_reduction_to_lineart) && (output_format == XSANE_PNM)) || /* save PNM but do not reduce to lineart (if lineart) */
      (v->keep_viewer_pnm_format)) /* we have to make sure that we save in viewer pnm format */
  {
    if (xsane_create_secure_file(v->output_filename)) /* remove possibly existing symbolic links for security */
    {
     char err_buf[TEXTBUFSIZE];

      free(inputfilename);
      snprintf(err_buf, sizeof(err_buf), "%s %s %s\n", ERR_DURING_SAVE, ERR_CREATE_SECURE_FILE, v->output_filename);
      xsane_back_gtk_error(err_buf, TRUE);
      xsane_viewer_set_sensitivity(v, TRUE);
     return; /* error */
    }

    snprintf(buf, sizeof(buf), "%s: %s", PROGRESS_SAVING_DATA, v->output_filename);
    gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), buf);

    xsane_copy_file_by_name(v->output_filename, v->filename, v->progress_bar, &v->cancel_save);
  }
  else
  {
    xsane_save_image_as(v->output_filename, inputfilename, output_format, v->cms_enable, v->cms_function, v->cms_intent, v->cms_bpc, v->progress_bar, &v->cancel_save);
  }

  free(inputfilename);

  v->image_saved = TRUE;

  v->last_saved_filename = strdup(v->output_filename);
  snprintf(buf, sizeof(buf), "%s %s - %s", WINDOW_VIEWER, v->last_saved_filename, xsane.device_text);
  gtk_window_set_title(GTK_WINDOW(v->top), buf);

  if (xsane.print_filenames) /* print created filenames to stdout? */
  {
    if (v->output_filename[0] != '/') /* relative path */
    {
     char pathname[512];
     const char *cwd = getcwd(pathname, sizeof(pathname));
      printf("XSANE_IMAGE_FILENAME: %s/%s\n",
             cwd? cwd: "(unknown_dir)",
             v->output_filename);
      fflush(stdout);
    }
    else /* absolute path */
    {
      printf("XSANE_IMAGE_FILENAME: %s\n", v->output_filename);
      fflush(stdout);
    }
  }

  xsane_viewer_set_sensitivity(v, TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_ocr_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;
 char outputfilename[1024];
 char *extensionptr;
 char windowname[TEXTBUFSIZE];
 int abort = 0;

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_ocr_callback: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_ocr_callback\n");

  xsane_viewer_set_sensitivity(v, FALSE);

  strncpy(outputfilename, preferences.filename, sizeof(outputfilename)-5);

  extensionptr = strchr(outputfilename, '.');
  if (!extensionptr)
  {
    extensionptr=outputfilename + strlen(outputfilename);
  }
  strcpy(extensionptr, ".txt");
 
  snprintf(windowname, sizeof(windowname), "%s %s %s", xsane.prog_name, WINDOW_OCR_OUTPUT_FILENAME, xsane.device_text);
 
  umask((mode_t) preferences.directory_umask); /* define new file permissions */
  abort = xsane_back_gtk_get_filename(windowname, outputfilename, sizeof(outputfilename), outputfilename, NULL, NULL, XSANE_FILE_CHOOSER_ACTION_SAVE, XSANE_GET_FILENAME_SHOW_FILETYPE, XSANE_FILE_FILTER_ALL | XSANE_FILE_FILTER_IMAGES, XSANE_FILE_FILTER_IMAGES);
  umask(XSANE_DEFAULT_UMASK); /* define new file permissions */ 

  if (abort)
  {
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  while (gtk_events_pending()) /* give gtk the chance to remove the file selection dialog */
  {
    gtk_main_iteration();
  }

  xsane_save_image_as_text(outputfilename, v->filename, v->progress_bar, &v->cancel_save);

  xsane_viewer_set_sensitivity(v, TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_clone_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;
 char outfilename[PATH_MAX];

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_clone_callback: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_clone_callback\n");

  xsane_viewer_set_sensitivity(v, FALSE);

  xsane_back_gtk_make_path(sizeof(outfilename), outfilename, 0, 0, "xsane-viewer-", xsane.dev_name, ".ppm", XSANE_PATH_TMP);
  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), PROGRESS_CLONING_DATA);
  xsane_copy_file_by_name(outfilename, v->filename, v->progress_bar, &v->cancel_save);

  xsane_viewer_set_sensitivity(v, TRUE);

  if (v->last_saved_filename)
  {
   char buf[TEXTBUFSIZE];
    snprintf(buf, sizeof(buf), "%s%s", FILENAME_PREFIX_CLONE_OF, v->last_saved_filename);
    xsane_viewer_new(outfilename, v->selection_filetype, v->allow_reduction_to_lineart, buf, v->allow_modification, v->image_saved);
  }
  else
  {
    xsane_viewer_new(outfilename, v->selection_filetype, v->allow_reduction_to_lineart, NULL, v->allow_modification, v->image_saved);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_adjustment_double_changed(GtkAdjustment *adj_data, double *val)
{
  *val = gtk_adjustment_get_value(adj_data);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_adjustment_int_changed(GtkAdjustment *adj_data, int *val)
{
  *val = (int) gtk_adjustment_get_value(adj_data);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_button_changed(GtkWidget *button, int *val)
{
  *val = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button));
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_scale_set_scale_value_and_adjustments(GtkAdjustment *adj_data, double *scale_val)
{
 GtkAdjustment *adj;
 int image_width, image_height;

  *scale_val = gtk_adjustment_get_value(adj_data);

  image_width  = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(adj_data), "image_width"));
  image_height = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(adj_data), "image_height"));

  adj = (GtkAdjustment*) g_object_get_data(G_OBJECT(adj_data), "size-x-adjustment");
  if ((adj) && (image_width))
  {
    gtk_adjustment_set_value(adj, (*scale_val) * image_width);
  }

  adj = (GtkAdjustment*) g_object_get_data(G_OBJECT(adj_data), "size-y-adjustment");
  if ((adj) && (image_height))
  {
    gtk_adjustment_set_value(adj, (*scale_val) * image_height);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_scale_set_size_x_value_and_adjustments(GtkAdjustment *adj_data, double *scale_val)
{
 GtkAdjustment *adj;
 int image_width;

  image_width  = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(adj_data), "image_width"));

  if (!image_width)
  {
    return; /* we are not able to calculate the scale value */
  }

  *scale_val = gtk_adjustment_get_value(adj_data) / image_width;

  adj = (GtkAdjustment*) g_object_get_data(G_OBJECT(adj_data), "scale-adjustment");
  if (adj)
  {
    gtk_adjustment_set_value(adj, *scale_val);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_scale_set_size_y_value_and_adjustments(GtkAdjustment *adj_data, double *scale_val)
{
 GtkAdjustment *adj;
 int image_height;

  image_height = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(adj_data), "image_height"));

  if (!image_height)
  {
    return; /* we are not able to calculate the scale value */
  }

  *scale_val = gtk_adjustment_get_value(adj_data) / image_height;

  adj = (GtkAdjustment*) g_object_get_data(G_OBJECT(adj_data), "scale-adjustment");
  if (adj)
  {
    gtk_adjustment_set_value(adj, *scale_val);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_scale_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;
 GtkWidget *selection_dialog;
 GtkWidget *frame;
 GtkWidget *hbox, *vbox;
 GtkWidget *button;
 GtkWidget *scale_widget, *scalex_widget, *scaley_widget;
 GtkAdjustment *adjustment_size_x;
 GtkAdjustment *adjustment_size_y;
 GtkWidget *spinbutton;
 GdkPixbuf *pixbuf;
 GtkWidget *pixmapwidget;
 char buf[TEXTBUFSIZE];
 FILE *infile;
 Image_info image_info;

  if (v->block_actions == TRUE) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_scale_callback: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_scale_callback\n");

  xsane_viewer_set_sensitivity(v, FALSE);
  v->block_actions = 2; /* do not set it to TRUE because we have to recall this dialog! */

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    fclose(infile);

    DBG(DBG_error, "could not read pnm header of %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  fclose(infile);


  if (v->output_filename)
  {
    snprintf(buf, sizeof(buf), "%s: %s", WINDOW_SCALE, v->output_filename); 
  }
  else
  {
    snprintf(buf, sizeof(buf), WINDOW_SCALE); 
  }

  if (v->active_dialog) /* use active dialog */
  {
    selection_dialog = v->active_dialog;
    gtk_container_foreach(GTK_CONTAINER(selection_dialog), (GtkCallback) gtk_widget_destroy, NULL);
    if (!v->bind_scale)
    {
      v->y_scale_factor = v->x_scale_factor;
    }
  }
  else /* first time the dialog is opened */
  {
    selection_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_resizable(GTK_WINDOW(selection_dialog), FALSE);
    gtk_window_set_position(GTK_WINDOW(selection_dialog), GTK_WIN_POS_MOUSE);
    gtk_window_set_title(GTK_WINDOW(selection_dialog), buf);
    xsane_set_window_icon(selection_dialog, 0);
    g_signal_connect(G_OBJECT(selection_dialog), "destroy", G_CALLBACK(xsane_viewer_dialog_cancel), (void *) v);

    v->active_dialog = selection_dialog;
    v->x_scale_factor = 1.0;
    v->y_scale_factor = 1.0;
    v->bind_scale = TRUE;
  }

  frame = gtk_frame_new(0);
  gtk_container_set_border_width(GTK_CONTAINER(frame), 4);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_container_add(GTK_CONTAINER(selection_dialog), frame);
  gtk_widget_show(frame);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(vbox), 4); 
  gtk_container_add(GTK_CONTAINER(frame), vbox);
  gtk_widget_show(vbox);

  /* bind scale */
  button = gtk_check_button_new_with_label(BUTTON_SCALE_BIND);
  gtk_box_pack_start(GTK_BOX(vbox), button, FALSE, FALSE, 5);
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), v->bind_scale);
  g_signal_connect(G_OBJECT(button), "toggled", G_CALLBACK(xsane_viewer_button_changed), (void *) &v->bind_scale);
  g_signal_connect_after(G_OBJECT(button), "toggled", G_CALLBACK(xsane_viewer_scale_callback), (void *) v);
  gtk_widget_show(button);

  if (v->bind_scale)
  {
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(hbox), 4); 
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);
    gtk_widget_show(hbox);

    /* scale factor: <-> */
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(hbox), zoom_xpm, 
                                DESC_SCALE_FACTOR,
                                0.01, 4.0, 0.01, 0.1, 2, &v->x_scale_factor, &scale_widget,
                                0, xsane_viewer_scale_set_scale_value_and_adjustments,
                                TRUE);

    /* x-size */
    pixbuf = gdk_pixbuf_new_from_xpm_data(size_x_xpm);
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 20);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);

    adjustment_size_x = (GtkAdjustment *) gtk_adjustment_new(v->x_scale_factor * image_info.image_width , 0.01 * image_info.image_width, 4.0 * image_info.image_width, 1.0, 5.0, 0.0);
    spinbutton = gtk_spin_button_new(adjustment_size_x, 0, 0);
    g_signal_connect(G_OBJECT(adjustment_size_x), "value_changed", G_CALLBACK(xsane_viewer_scale_set_size_x_value_and_adjustments), (void *) &v->x_scale_factor);
    gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spinbutton), FALSE);
    gtk_widget_set_size_request(spinbutton, 80, -1);
    gtk_box_pack_start(GTK_BOX(hbox), spinbutton, FALSE, FALSE, 0);
    gtk_widget_show(spinbutton);
    xsane_back_gtk_set_tooltip(spinbutton, DESC_SCALE_WIDTH); 

    /* y-size */
    pixbuf = gdk_pixbuf_new_from_xpm_data(size_y_xpm);
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 20);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);

    adjustment_size_y = (GtkAdjustment *) gtk_adjustment_new(v->x_scale_factor * image_info.image_height , 0.01 * image_info.image_height, 4.0 * image_info.image_height, 1.0, 5.0, 0.0);
    spinbutton = gtk_spin_button_new(adjustment_size_y, 0, 0);
    g_signal_connect(G_OBJECT(adjustment_size_y), "value_changed", G_CALLBACK(xsane_viewer_scale_set_size_y_value_and_adjustments), (void *) &v->x_scale_factor);
    gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spinbutton), FALSE);
    gtk_widget_set_size_request(spinbutton, 80, -1);
    gtk_box_pack_start(GTK_BOX(hbox), spinbutton, FALSE, FALSE, 0);
    gtk_widget_show(spinbutton);
    xsane_back_gtk_set_tooltip(spinbutton, DESC_SCALE_HEIGHT); 

    g_object_set_data(G_OBJECT(scale_widget), "size-x-adjustment", (void *) adjustment_size_x);
    g_object_set_data(G_OBJECT(scale_widget), "size-y-adjustment", (void *) adjustment_size_y);
    g_object_set_data(G_OBJECT(scale_widget), "image_width",       GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(scale_widget), "image_height",      GINT_TO_POINTER(image_info.image_height));

    g_object_set_data(G_OBJECT(adjustment_size_x), "scale-adjustment",   (void *) scale_widget);
    g_object_set_data(G_OBJECT(adjustment_size_x), "size-y-adjustment",  (void *) adjustment_size_y);
    g_object_set_data(G_OBJECT(adjustment_size_x), "image_width",        GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(adjustment_size_x), "image_height",       GINT_TO_POINTER(image_info.image_height));

    g_object_set_data(G_OBJECT(adjustment_size_y), "scale-adjustment",   (void *) scale_widget);
    g_object_set_data(G_OBJECT(adjustment_size_y), "size-x-adjustment",  (void *) adjustment_size_x);
    g_object_set_data(G_OBJECT(adjustment_size_y), "image_width",        GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(adjustment_size_y), "image_height",       GINT_TO_POINTER(image_info.image_height));
  }
  else
  {
    /* X */
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(hbox), 4); 
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);
    gtk_widget_show(hbox);

    /* x_scale factor: <-> */
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(hbox), zoom_x_xpm,
                                DESC_X_SCALE_FACTOR,
                                0.01, 4.0, 0.01, 0.1, 2, &v->x_scale_factor, &scalex_widget,
                                0, xsane_viewer_scale_set_scale_value_and_adjustments,
                                TRUE);

    /* x-size */
    pixbuf = gdk_pixbuf_new_from_xpm_data(size_x_xpm);
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 20);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);

    adjustment_size_x = (GtkAdjustment *) gtk_adjustment_new(v->x_scale_factor * image_info.image_width , 0.01 * image_info.image_width, 4.0 * image_info.image_width, 1.0, 5.0, 0.0);
    spinbutton = gtk_spin_button_new(adjustment_size_x, 0, 0);
    g_signal_connect(G_OBJECT(adjustment_size_x), "value_changed", G_CALLBACK(xsane_viewer_scale_set_size_x_value_and_adjustments), (void *) &v->x_scale_factor);
    gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spinbutton), FALSE);
    gtk_widget_set_size_request(spinbutton, 80, -1);
    gtk_box_pack_start(GTK_BOX(hbox), spinbutton, FALSE, FALSE, 0);
    gtk_widget_show(spinbutton);
    xsane_back_gtk_set_tooltip(spinbutton, DESC_SCALE_WIDTH); 

    g_object_set_data(G_OBJECT(scalex_widget), "size-x-adjustment",  (void *) adjustment_size_x);
    g_object_set_data(G_OBJECT(scalex_widget), "image_width",        GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(scalex_widget), "image_height",       GINT_TO_POINTER(image_info.image_height));

    g_object_set_data(G_OBJECT(adjustment_size_x), "scale-adjustment",   (void *) scalex_widget);
    g_object_set_data(G_OBJECT(adjustment_size_x), "image_width",        GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(adjustment_size_x), "image_height",       GINT_TO_POINTER(image_info.image_height));


    /* Y */
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(hbox), 4); 
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);
    gtk_widget_show(hbox);

    /* y_scale factor: <-> */
    xsane_range_new_with_pixbuf(gtk_widget_get_window(xsane.xsane_window), GTK_BOX(hbox), zoom_y_xpm,
                                DESC_Y_SCALE_FACTOR,
                                0.01, 4.0, 0.01, 0.1, 2, &v->y_scale_factor, &scaley_widget,
                                0, xsane_viewer_scale_set_scale_value_and_adjustments,
                                TRUE);

    /* y-size */
    pixbuf = gdk_pixbuf_new_from_xpm_data(size_y_xpm);
    pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
    gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 20);
    gtk_widget_show(pixmapwidget);
    g_object_unref(pixbuf);

    adjustment_size_y = (GtkAdjustment *) gtk_adjustment_new(v->y_scale_factor * image_info.image_height , 0.01 * image_info.image_height, 4.0 * image_info.image_height, 1.0, 5.0, 0.0);
    spinbutton = gtk_spin_button_new(adjustment_size_y, 0, 0);
    g_signal_connect(G_OBJECT(adjustment_size_y), "value_changed", G_CALLBACK(xsane_viewer_scale_set_size_y_value_and_adjustments), (void *) &v->y_scale_factor);
    gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spinbutton), FALSE);
    gtk_widget_set_size_request(spinbutton, 80, -1);
    gtk_box_pack_start(GTK_BOX(hbox), spinbutton, FALSE, FALSE, 0);
    gtk_widget_show(spinbutton);
    xsane_back_gtk_set_tooltip(spinbutton, DESC_SCALE_HEIGHT); 

    g_object_set_data(G_OBJECT(scaley_widget), "size-y-adjustment", (void *) adjustment_size_y);
    g_object_set_data(G_OBJECT(scaley_widget), "image_width",       GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(scaley_widget), "image_height",      GINT_TO_POINTER(image_info.image_height));

    g_object_set_data(G_OBJECT(adjustment_size_y), "scale-adjustment",   (void *) scaley_widget);
    g_object_set_data(G_OBJECT(adjustment_size_y), "image_width",        GINT_TO_POINTER(image_info.image_width));
    g_object_set_data(G_OBJECT(adjustment_size_y), "image_height",       GINT_TO_POINTER(image_info.image_height));
  }

  /* Apply Cancel */

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 4); 
  gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);
  gtk_widget_show(hbox);

  button = gtk_button_new_with_label(BUTTON_APPLY);
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_viewer_scale_image), (void *) v);
  g_signal_connect_swapped(G_OBJECT(button), "clicked", G_CALLBACK(gtk_widget_destroy), G_OBJECT(selection_dialog));

  gtk_container_add(GTK_CONTAINER(hbox), button);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_CANCEL);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_viewer_dialog_cancel), (void *) v);
  g_signal_connect_swapped(G_OBJECT(button), "clicked", G_CALLBACK(gtk_widget_destroy), G_OBJECT(selection_dialog));
  gtk_container_add(GTK_CONTAINER(hbox), button);
  gtk_widget_show(button);

  gtk_widget_show(selection_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_despeckle_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;
 GtkWidget *selection_dialog;
 GtkWidget *frame;
 GtkWidget *hbox, *vbox;
 GtkWidget *label, *spinbutton, *button;
 GtkAdjustment *adjustment;
 char buf[TEXTBUFSIZE];

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_despeckle_callback: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_despeckle_callback\n");

  xsane_viewer_set_sensitivity(v, FALSE);

  if (v->output_filename)
  {
    snprintf(buf, sizeof(buf), "%s: %s", WINDOW_DESPECKLE, v->output_filename); 
  }
  else
  {
    snprintf(buf, sizeof(buf), WINDOW_DESPECKLE); 
  }

  selection_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(selection_dialog), GTK_WIN_POS_MOUSE);
  gtk_window_set_title(GTK_WINDOW(selection_dialog), buf);
  xsane_set_window_icon(selection_dialog, 0);
  g_signal_connect(G_OBJECT(selection_dialog), "destroy", G_CALLBACK(xsane_viewer_dialog_cancel), (void *) v);

  v->active_dialog = selection_dialog;

  frame = gtk_frame_new(0);
  gtk_container_set_border_width(GTK_CONTAINER(frame), 4);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_container_add(GTK_CONTAINER(selection_dialog), frame);
  gtk_widget_show(frame);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(vbox), 4); 
  gtk_container_add(GTK_CONTAINER(frame), vbox);
  gtk_widget_show(vbox);

  /* Despeckle radius: <-> */

  v->despeckle_radius = 2;

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 5);
  gtk_widget_show(hbox);

  label = gtk_label_new(TEXT_DESPECKLE_RADIUS); 
  gtk_box_pack_start(GTK_BOX(hbox), label, FALSE, FALSE, 10);
  gtk_widget_show(label);

  adjustment = (GtkAdjustment *) gtk_adjustment_new(2.0, 2.0, 10.0, 1.0, 5.0, 0.0);
  spinbutton = gtk_spin_button_new(adjustment, 0, 0);
  g_signal_connect(G_OBJECT(adjustment), "value_changed", G_CALLBACK(xsane_viewer_adjustment_int_changed), (void *) &v->despeckle_radius);
  gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spinbutton), TRUE);
  gtk_box_pack_end(GTK_BOX(hbox), spinbutton, FALSE, FALSE, 10);
  gtk_widget_show(spinbutton);

  /* Apply Cancel */

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 4); 
  gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);
  gtk_widget_show(hbox);

  button = gtk_button_new_with_label(BUTTON_APPLY);
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_viewer_despeckle_image), (void *) v);
  g_signal_connect_swapped(G_OBJECT(button), "clicked", G_CALLBACK(gtk_widget_destroy), G_OBJECT(selection_dialog));
  gtk_container_add(GTK_CONTAINER(hbox), button);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_CANCEL);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_viewer_dialog_cancel), (void *) v);
  g_signal_connect_swapped(G_OBJECT(button), "clicked", G_CALLBACK(gtk_widget_destroy), G_OBJECT(selection_dialog));
  gtk_container_add(GTK_CONTAINER(hbox), button);
  gtk_widget_show(button);

  gtk_widget_show(selection_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_blur_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;
 GtkWidget *selection_dialog;
 GtkWidget *frame;
 GtkWidget *hbox, *vbox;
 GtkWidget *label, *spinbutton, *button;
 GtkAdjustment *adjustment;
 char buf[TEXTBUFSIZE];

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_blur_callback: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_blur_callback\n");

  xsane_viewer_set_sensitivity(v, FALSE);

  if (v->output_filename)
  {
    snprintf(buf, sizeof(buf), "%s: %s", WINDOW_BLUR, v->output_filename); 
  }
  else
  {
    snprintf(buf, sizeof(buf), WINDOW_BLUR); 
  }

  selection_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_position(GTK_WINDOW(selection_dialog), GTK_WIN_POS_MOUSE);
  gtk_window_set_title(GTK_WINDOW(selection_dialog), buf);
  xsane_set_window_icon(selection_dialog, 0);
  g_signal_connect(G_OBJECT(selection_dialog), "destroy", G_CALLBACK(xsane_viewer_dialog_cancel), (void *) v);

  v->active_dialog = selection_dialog;

  frame = gtk_frame_new(0);
  gtk_container_set_border_width(GTK_CONTAINER(frame), 4);
  gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
  gtk_container_add(GTK_CONTAINER(selection_dialog), frame);
  gtk_widget_show(frame);

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(vbox), 4); 
  gtk_container_add(GTK_CONTAINER(frame), vbox);
  gtk_widget_show(vbox);


  /* Blur radius: <-> */

  v->blur_radius = 1.0;

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 5);
  gtk_widget_show(hbox);

  label = gtk_label_new(TEXT_BLUR_RADIUS); 
  gtk_box_pack_start(GTK_BOX(hbox), label, FALSE, FALSE, 10);
  gtk_widget_show(label);

  adjustment = (GtkAdjustment *) gtk_adjustment_new(1.0, 1.0, 20.0, 0.1, 1.0, 0.0);
  spinbutton = gtk_spin_button_new(adjustment, 0, 2);
  g_signal_connect(G_OBJECT(adjustment), "value_changed", G_CALLBACK(xsane_viewer_adjustment_double_changed), (void *) &v->blur_radius);
  gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spinbutton), TRUE);
  gtk_box_pack_end(GTK_BOX(hbox), spinbutton, FALSE, FALSE, 10);
  gtk_widget_show(spinbutton);

  /* Apply Cancel */

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 4); 
  gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);
  gtk_widget_show(hbox);

  button = gtk_button_new_with_label(BUTTON_APPLY);
  gtk_widget_set_can_default(button, TRUE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_viewer_blur_image), (void *) v);
  gtk_container_add(GTK_CONTAINER(hbox), button);
  gtk_widget_grab_default(button);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_CANCEL);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_viewer_dialog_cancel), (void *) v);
  g_signal_connect_swapped(G_OBJECT(button), "clicked", G_CALLBACK(gtk_widget_destroy), G_OBJECT(selection_dialog));
  gtk_container_add(GTK_CONTAINER(hbox), button);
  gtk_widget_show(button);

  gtk_widget_show(selection_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_undo_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_undo_callback\n");

  if (!v->undo_filename)
  {
    DBG(DBG_info, "no undo file\n");
   return;
  }

  DBG(DBG_info, "removing file %s\n", v->filename);
  remove(v->filename);

  DBG(DBG_info, "using undo file %s\n", v->undo_filename);
  v->filename = v->undo_filename;

  v->undo_filename = NULL;
  v->image_saved = FALSE;

  xsane_viewer_read_image(v);

  if (v->last_saved_filename)
  {
   char buf[TEXTBUFSIZE];
    snprintf(buf, sizeof(buf), "%s (%s) - %s", WINDOW_VIEWER, v->last_saved_filename, xsane.device_text);
    gtk_window_set_title(GTK_WINDOW(v->top), buf);
  }

  gtk_widget_set_sensitive(GTK_WIDGET(v->undo), FALSE);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo_menu_item), FALSE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_scale_image(GtkWidget *window, gpointer data)
{
 FILE *outfile;
 FILE *infile;
 char outfilename[PATH_MAX];
 Viewer *v = (Viewer *) data;
 Image_info image_info;

  DBG(DBG_proc, "xsane_viewer_scale_image\n");

  gtk_widget_destroy(v->active_dialog);

  xsane_viewer_set_sensitivity(v, FALSE);

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    fclose(infile);

    DBG(DBG_error, "could not read pnm header of file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  DBG(DBG_info, "scaling image %s with geometry: %d x %d x %d, %d channels\n", v->filename, image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);

  xsane_back_gtk_make_path(sizeof(outfilename), outfilename, 0, 0, "xsane-viewer-", xsane.dev_name, ".ppm", XSANE_PATH_TMP);

  outfile = fopen(outfilename, "wb");
  if (!outfile)
  {
    DBG(DBG_error, "could not save file %s\n", outfilename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), PROGRESS_SCALING_DATA);

  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  if (v->bind_scale)
  {
    v->y_scale_factor = v->x_scale_factor;
  }

  xsane_save_scaled_image(outfile, infile, &image_info, v->x_scale_factor, v->y_scale_factor, v->progress_bar, &v->cancel_save);

  fclose(infile);
  fclose(outfile);

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), "");
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  if (v->undo_filename)
  {
    DBG(DBG_info, "removing file %s\n", v->undo_filename);
    remove(v->undo_filename);
    free(v->undo_filename);
  }

  v->undo_filename = v->filename;
  DBG(DBG_info, "undo file is %s\n", v->undo_filename);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo), TRUE);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo_menu_item), TRUE);

  v->filename = strdup(outfilename);
  v->image_saved = FALSE;

  xsane_viewer_read_image(v);

  if (v->last_saved_filename)
  {
   char buf[TEXTBUFSIZE];
    snprintf(buf, sizeof(buf), "%s (%s) - %s", WINDOW_VIEWER, v->last_saved_filename, xsane.device_text);
    gtk_window_set_title(GTK_WINDOW(v->top), buf);
  }

  xsane_viewer_set_sensitivity(v, TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_despeckle_image(GtkWidget *window, gpointer data)
{
 FILE *outfile;
 FILE *infile;
 char outfilename[PATH_MAX];
 Viewer *v = (Viewer *) data;
 Image_info image_info;

  DBG(DBG_proc, "xsane_viewer_despeckle_image\n");

  gtk_widget_destroy(v->active_dialog);

  xsane_viewer_set_sensitivity(v, FALSE);

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    DBG(DBG_error, "could not read pnm header of file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  DBG(DBG_info, "despeckling image %s with geometry: %d x %d x %d, %d channels\n", v->filename, image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);

  xsane_back_gtk_make_path(sizeof(outfilename), outfilename, 0, 0, "xsane-viewer-", xsane.dev_name, ".ppm", XSANE_PATH_TMP);

  outfile = fopen(outfilename, "wb");
  if (!outfile)
  {
    DBG(DBG_error, "could not save file %s\n", outfilename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), PROGRESS_DESPECKLING_DATA);

  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  xsane_save_despeckle_image(outfile, infile, &image_info, v->despeckle_radius, v->progress_bar, &v->cancel_save);

  fclose(infile);
  fclose(outfile);

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), "");
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  if (v->undo_filename)
  {
    DBG(DBG_info, "removing file %s\n", v->undo_filename);
    remove(v->undo_filename);
    free(v->undo_filename);
  }

  v->undo_filename = v->filename;
  DBG(DBG_info, "undo file is %s\n", v->undo_filename);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo), TRUE);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo_menu_item), TRUE);

  v->filename = strdup(outfilename);
  v->image_saved = FALSE;

  xsane_viewer_read_image(v);

  if (v->last_saved_filename)
  {
   char buf[TEXTBUFSIZE];
    snprintf(buf, sizeof(buf), "%s (%s) - %s", WINDOW_VIEWER, v->last_saved_filename, xsane.device_text);
    gtk_window_set_title(GTK_WINDOW(v->top), buf);
  }

  xsane_viewer_set_sensitivity(v, TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_blur_image(GtkWidget *window, gpointer data)
{
 FILE *outfile;
 FILE *infile;
 char outfilename[PATH_MAX];
 Viewer *v = (Viewer *) data;
 Image_info image_info;

  DBG(DBG_proc, "xsane_viewer_blur_image\n");

  gtk_widget_destroy(v->active_dialog);

  xsane_viewer_set_sensitivity(v, FALSE);

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    DBG(DBG_error, "could not read pnm header of file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  DBG(DBG_info, "bluring image %s with geometry: %d x %d x %d, %d channels\n", v->filename, image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);

  xsane_back_gtk_make_path(sizeof(outfilename), outfilename, 0, 0, "xsane-viewer-", xsane.dev_name, ".ppm", XSANE_PATH_TMP);

  outfile = fopen(outfilename, "wb");
  if (!outfile)
  {
    DBG(DBG_error, "could not save file %s\n", outfilename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), PROGRESS_BLURING_DATA);

  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  xsane_save_blur_image(outfile, infile, &image_info, v->blur_radius, v->progress_bar, &v->cancel_save);

  fclose(infile);
  fclose(outfile);

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), "");
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  if (v->undo_filename)
  {
    DBG(DBG_info, "removing file %s\n", v->undo_filename);
    remove(v->undo_filename);
    free(v->undo_filename);
  }

  v->undo_filename = v->filename;
  DBG(DBG_info, "undo file is %s\n", v->undo_filename);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo), TRUE);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo_menu_item), TRUE);

  v->filename = strdup(outfilename);
  v->image_saved = FALSE;

  xsane_viewer_read_image(v);

  if (v->last_saved_filename)
  {
   char buf[TEXTBUFSIZE];
    snprintf(buf, sizeof(buf), "%s (%s) - %s", WINDOW_VIEWER, v->last_saved_filename, xsane.device_text);
    gtk_window_set_title(GTK_WINDOW(v->top), buf);
  }

  xsane_viewer_set_sensitivity(v, TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_rotate(Viewer *v, guint rotation)
{
 FILE *outfile;
 FILE *infile;
 char outfilename[PATH_MAX];
 Image_info image_info;

  if (v->block_actions) /* actions blocked: return */
  {
    gdk_display_beep(gdk_display_get_default());
    DBG(DBG_info, "xsane_viewer_rotate: actions are blocked\n");
   return;
  }

  DBG(DBG_proc, "xsane_viewer_rotate(%u)\n", rotation);

  xsane_viewer_set_sensitivity(v, FALSE);

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);

   return;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    DBG(DBG_error, "could not read pnm header of file %s\n", v->filename);
    xsane_viewer_set_sensitivity(v, TRUE);
   return;
  }

  DBG(DBG_info, "rotating image %s with geometry: %d x %d x %d, %d channels\n", v->filename, image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);

  xsane_back_gtk_make_path(sizeof(outfilename), outfilename, 0, 0, "xsane-viewer-", xsane.dev_name, ".ppm", XSANE_PATH_TMP);

  outfile = fopen(outfilename, "wb");
  if (!outfile)
  {
    DBG(DBG_error, "could not save file %s\n", outfilename);
    xsane_viewer_set_sensitivity(v, TRUE);

   return;
  }

  if (rotation <4)
  {
    gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), PROGRESS_ROTATING_DATA);
  }
  else
  {
    gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), PROGRESS_MIRRORING_DATA);
  }

  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  xsane_save_rotate_image(outfile, infile, &image_info, rotation, v->progress_bar, &v->cancel_save);

  fclose(infile);
  fclose(outfile);

  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), "");
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(v->progress_bar), 0.0);

  if (v->undo_filename)
  {
    DBG(DBG_info, "removing file %s\n", v->undo_filename);
    remove(v->undo_filename);
    free(v->undo_filename);
  }

  v->undo_filename = v->filename;
  DBG(DBG_info, "undo file is %s\n", v->undo_filename);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo), TRUE);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo_menu_item), TRUE);

  v->filename = strdup(outfilename);
  v->image_saved = FALSE;

  xsane_viewer_read_image(v);

  if (v->last_saved_filename)
  {
   char buf[TEXTBUFSIZE];
    snprintf(buf, sizeof(buf), "%s (%s) - %s", WINDOW_VIEWER, v->last_saved_filename, xsane.device_text);
    gtk_window_set_title(GTK_WINDOW(v->top), buf);
  }

  xsane_viewer_set_sensitivity(v, TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_rotate90_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_rotate90_callback\n");
  xsane_viewer_rotate(v, 1);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_rotate180_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_rotate180_callback\n");
  xsane_viewer_rotate(v, 2);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_rotate270_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_rotate270_callback\n");
  xsane_viewer_rotate(v, 3);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_mirror_x_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_mirror_x_callback\n");
  xsane_viewer_rotate(v, 4);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_mirror_y_callback(GtkWidget *window, gpointer data)
{
 Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_mirror_y_callback\n");
  xsane_viewer_rotate(v, 6);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_zoom_callback(GtkWidget *widget, gpointer data)
{
  GValue value=G_VALUE_INIT;
  Viewer *v = (Viewer *) data;

  DBG(DBG_proc, "xsane_viewer_zoom_callback\n");

  GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(widget));
  GtkTreeIter iter;
  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(widget), &iter);
  gtk_tree_model_get_value(model, &iter, 1, &value);
  int val = g_value_get_int(&value);
  g_value_unset(&value);

  v->zoom = val / 100.0;
  DBG(DBG_info, "setting zoom factor to %f\n", v->zoom);
  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_viewer_file_build_menu(Viewer *v)
{
 GtkWidget *menu, *item;
 
  DBG(DBG_proc, "xsane_viewer_file_build_menu\n");
 
  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);
 
  /* XSane save dialog */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_SAVE_IMAGE);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_save_callback), v);
  gtk_widget_show(item);
  v->save_menu_item = item;

  /* XSane save as text (ocr) */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_OCR);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_ocr_callback), v);
  gtk_widget_show(item);
  v->ocr_menu_item = item;

  /* Clone */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_CLONE);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_clone_callback), v);
  gtk_widget_show(item);
  v->clone_menu_item = item;

 
  /* Close */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_CLOSE);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_Q, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_object_set_data(G_OBJECT(item), "Viewer", (void *) v);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_close_callback), v);
  gtk_widget_show(item);
 
  return menu;    
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_viewer_edit_build_menu(Viewer *v)
{
 GtkWidget *menu, *item;
 
  DBG(DBG_proc, "xsane_viewer_edit_build_menu\n");
 
  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);
 
  /* undo  */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_UNDO);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_undo_callback), v);
  gtk_widget_show(item);
  v->undo_menu_item = item;

 return menu;    
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_viewer_filters_build_menu(Viewer *v)
{
 GtkWidget *menu, *item;
 
  DBG(DBG_proc, "xsane_viewer_filters_build_menu\n");
 
  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);
 
  /* Despeckle */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_DESPECKLE);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_despeckle_callback), v);
  gtk_widget_show(item);
  v->despeckle_menu_item = item;
 
 
  /* Blur */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_BLUR);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_Q, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_blur_callback), v);
  gtk_widget_show(item);
  v->blur_menu_item = item;
 
 return menu;    
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_viewer_geometry_build_menu(Viewer *v)
{
 GtkWidget *menu, *item;
 
  DBG(DBG_proc, "xsane_viewer_geometry_build_menu\n");
 
  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);
 

  /* Scale */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_SCALE);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_I, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_scale_callback), v);
  gtk_widget_show(item);


  /* insert separator: */
                                                                                             
  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

 
  /* rotate90 */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_ROTATE90);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_1, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_rotate90_callback), v);
  gtk_widget_show(item);
 
 
  /* rotate180 */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_ROTATE180);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_2, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_rotate180_callback), v);
  gtk_widget_show(item);

 
  /* rotate270 */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_ROTATE270);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_3, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_rotate270_callback), v);
  gtk_widget_show(item);


  /* insert separator: */
                                                                                             
  item = gtk_menu_item_new();
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

 
  /* mirror_x */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_MIRROR_X);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_X, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_mirror_x_callback), v);
  gtk_widget_show(item);
 
 
  /* mirror_y */
 
  item = gtk_menu_item_new_with_label(MENU_ITEM_MIRROR_Y);
#if 0
  gtk_widget_add_accelerator(item, "activate", xsane.accelerator_group, GDK_KEY_Y, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED);
#endif
  gtk_container_add(GTK_CONTAINER(menu), item);
  g_signal_connect(G_OBJECT(item), "activate", G_CALLBACK(xsane_viewer_mirror_y_callback), v);
  gtk_widget_show(item);

 
 return menu;    
}

/* ---------------------------------------------------------------------------------------------------------------------- */

#ifdef HAVE_LIBLCMS
#define INTENT_PERCEPTUAL                 0
#define INTENT_RELATIVE_COLORIMETRIC      1
#define INTENT_SATURATION                 2
#define INTENT_ABSOLUTE_COLORIMETRIC      3

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_enable_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;

  v->cms_enable = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  DBG(DBG_proc, "xsane_viewer_set_cms_enable_callback (%d)\n", v->cms_enable);

  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_black_point_compensation_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;

  v->cms_bpc = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  DBG(DBG_proc, "xsane_viewer_set_cms_black_point_compensation_callback (%d)\n", v->cms_bpc);

  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_gamut_check_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;

  v->cms_gamut_check = (gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(widget)) != 0);
  DBG(DBG_proc, "xsane_viewer_set_cms_gamut_check_callback (%d)\n", v->cms_gamut_check);

  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_proofing_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;
 int val;

  g_signal_handlers_block_by_func(G_OBJECT(v->cms_proofing_widget[0]), G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_proofing_widget[1]), G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_proofing_widget[2]), G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);

  val = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "Selection"));

  DBG(DBG_proc, "xsane_viewer_set_cms_proofing_callback (%d)\n", val);

  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_proofing_widget[v->cms_proofing]), FALSE);
  v->cms_proofing = val;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_proofing_widget[v->cms_proofing]), TRUE);

  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_proofing_widget[0]), G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_proofing_widget[1]), G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_proofing_widget[2]), G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);

  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_intent_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;
 cmsUInt32Number val;

  g_signal_handlers_block_by_func(G_OBJECT(v->cms_intent_widget[0]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_intent_widget[1]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_intent_widget[2]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_intent_widget[3]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);

  val = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(widget), "Selection"));

  DBG(DBG_proc, "xsane_viewer_set_cms_intent_callback (%d)\n", val);

  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_intent_widget[v->cms_intent]), FALSE);
  v->cms_intent = val;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_intent_widget[v->cms_intent]), TRUE);

  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_intent_widget[0]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_intent_widget[1]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_intent_widget[2]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_intent_widget[3]), G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);

  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_proofing_intent_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;
 cmsUInt32Number val;

  g_signal_handlers_block_by_func(G_OBJECT(v->cms_proofing_intent_widget[0]), G_CALLBACK(xsane_viewer_set_cms_proofing_intent_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_proofing_intent_widget[1]), G_CALLBACK(xsane_viewer_set_cms_proofing_intent_callback), v);

  val = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(widget), "Selection"));

  DBG(DBG_proc, "xsane_viewer_set_cms_proofing_intent_callback (%d)\n", val);

  /* we have cms_proofing_intent = 1 and 3 and widget[0] and widget[1] => widget[(cms_proofing_intent-1)/2] */
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_proofing_intent_widget[(v->cms_proofing_intent-1)/2]), FALSE);
  v->cms_proofing_intent = val;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_proofing_intent_widget[(v->cms_proofing_intent-1)/2]), TRUE);

  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_proofing_intent_widget[0]), G_CALLBACK(xsane_viewer_set_cms_proofing_intent_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_proofing_intent_widget[1]), G_CALLBACK(xsane_viewer_set_cms_proofing_intent_callback), v);

  xsane_viewer_read_image(v);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_viewer_set_cms_gamut_alarm_color_callback(GtkWidget *widget, gpointer data)
{
 Viewer *v = (Viewer *) data;
 int val;
#ifdef HAVE_LIBLCMS2
 cmsUInt16Number alarm_codes[cmsMAXCHANNELS];
#endif

  g_signal_handlers_block_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[0]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[1]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[2]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[3]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[4]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_block_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[5]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);

  val = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "Selection"));

  DBG(DBG_proc, "xsane_viewer_set_cms_gamut_alarm_color_callback (%d)\n", val);

  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_gamut_alarm_color_widget[v->cms_gamut_alarm_color]), FALSE);
  v->cms_gamut_alarm_color = val;
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(v->cms_gamut_alarm_color_widget[v->cms_gamut_alarm_color]), TRUE);

#ifdef HAVE_LIBLCMS2
  switch(v->cms_gamut_alarm_color)
  {
    default:
    case 0: /* black */
      alarm_codes[0] = (cmsUInt16Number) 0;
      alarm_codes[1] = (cmsUInt16Number) 0;
      alarm_codes[2] = (cmsUInt16Number) 0;
     break;

    case 1: /* gray */
      alarm_codes[0] = (cmsUInt16Number) 128;
      alarm_codes[1] = (cmsUInt16Number) 128;
      alarm_codes[2] = (cmsUInt16Number) 128;
     break;

    case 2: /* white */
      alarm_codes[0] = (cmsUInt16Number) 255;
      alarm_codes[1] = (cmsUInt16Number) 255;
      alarm_codes[2] = (cmsUInt16Number) 255;
     break;

    case 3: /* red */
      alarm_codes[0] = (cmsUInt16Number) 255;
      alarm_codes[1] = (cmsUInt16Number) 0;
      alarm_codes[2] = (cmsUInt16Number) 0;
     break;

    case 4: /* green */
      alarm_codes[0] = (cmsUInt16Number) 0;
      alarm_codes[1] = (cmsUInt16Number) 255;
      alarm_codes[2] = (cmsUInt16Number) 0;
     break;

    case 5: /* blue */
      alarm_codes[0] = (cmsUInt16Number) 0;
      alarm_codes[1] = (cmsUInt16Number) 0;
      alarm_codes[2] = (cmsUInt16Number) 255;
     break;
  }

  cmsSetAlarmCodes(alarm_codes);
#else
  switch(v->cms_gamut_alarm_color)
  {
    default:
    case 0: /* black */
      cmsSetAlarmCodes(0, 0, 0);
     break;

    case 1: /* gray */
      cmsSetAlarmCodes(128, 128, 128);
     break;

    case 2: /* white */
      cmsSetAlarmCodes(255, 255, 255);
     break;

    case 3: /* red */
      cmsSetAlarmCodes(255, 0, 0);
     break;

    case 4: /* green */
      cmsSetAlarmCodes(0, 255, 0);
     break;

    case 5: /* blue */
      cmsSetAlarmCodes(0, 0, 255);
     break;
  }
#endif

  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[0]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[1]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[2]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[3]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[4]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_signal_handlers_unblock_by_func(G_OBJECT(v->cms_gamut_alarm_color_widget[5]), G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);

  if (v->cms_gamut_check)
  {
    xsane_viewer_read_image(v);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static GtkWidget *xsane_viewer_color_management_build_menu(Viewer *v)
{
 GtkWidget *menu, *item, *submenu, *subitem;
 
  DBG(DBG_proc, "xsane_viewer_color_management_build_menu\n");
 
  menu = gtk_menu_new();
  gtk_menu_set_accel_group(GTK_MENU(menu), xsane.accelerator_group);

  /* cms enable */
  item = gtk_check_menu_item_new_with_label(MENU_ITEM_CMS_ENABLE_COLOR_MANAGEMENT);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item), v->cms_enable);
  g_signal_connect(G_OBJECT(item), "toggled", G_CALLBACK(xsane_viewer_set_cms_enable_callback), v);
  gtk_widget_show(item);

  /* black point compensation */
  item = gtk_check_menu_item_new_with_label(MENU_ITEM_CMS_BLACK_POINT_COMPENSATION);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  if (v->cms_bpc)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item), TRUE);
  }
  g_signal_connect(G_OBJECT(item), "toggled", G_CALLBACK(xsane_viewer_set_cms_black_point_compensation_callback), v);
  gtk_widget_show(item);


  /* Output Device submenu */
  item = gtk_menu_item_new_with_label(MENU_ITEM_CMS_PROOFING);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  submenu = gtk_menu_new();

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_PROOF_OFF);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_proofing == 0)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 0);
  gtk_widget_show(subitem);
  v->cms_proofing_widget[0] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_PROOF_PRINTER);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_proofing == 1)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 1);
  gtk_widget_show(subitem);
  v->cms_proofing_widget[1] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_PROOF_CUSTOM);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_proofing == 2)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_proofing_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 2);
  gtk_widget_show(subitem);
  v->cms_proofing_widget[2] = subitem;

  gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), submenu);


  /* Intent submenu */
  item = gtk_menu_item_new_with_label(MENU_ITEM_CMS_RENDERING_INTENT);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  submenu = gtk_menu_new();

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_INTENT_PERCEPTUAL);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_intent == INTENT_PERCEPTUAL)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) INTENT_PERCEPTUAL);
  gtk_widget_show(subitem);
  v->cms_intent_widget[INTENT_PERCEPTUAL] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_INTENT_RELATIVE_COLORIMETRIC);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_intent == INTENT_RELATIVE_COLORIMETRIC)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) INTENT_RELATIVE_COLORIMETRIC);
  gtk_widget_show(subitem);
  v->cms_intent_widget[INTENT_RELATIVE_COLORIMETRIC] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_INTENT_ABSOLUTE_COLORIMETRIC);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_intent == INTENT_ABSOLUTE_COLORIMETRIC)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) INTENT_ABSOLUTE_COLORIMETRIC);
  gtk_widget_show(subitem);
  v->cms_intent_widget[INTENT_ABSOLUTE_COLORIMETRIC] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_INTENT_SATURATION);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_intent == INTENT_SATURATION)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_intent_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) INTENT_SATURATION);
  gtk_widget_show(subitem);
  v->cms_intent_widget[INTENT_SATURATION] = subitem;

  gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), submenu);
 

  /* proofing_intent submenu */
  item = gtk_menu_item_new_with_label(MENU_ITEM_CMS_PROOFING_INTENT);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  submenu = gtk_menu_new();

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_INTENT_RELATIVE_COLORIMETRIC);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_proofing_intent == INTENT_RELATIVE_COLORIMETRIC)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_proofing_intent_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) INTENT_RELATIVE_COLORIMETRIC);
  gtk_widget_show(subitem);
  v->cms_proofing_intent_widget[0] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_INTENT_ABSOLUTE_COLORIMETRIC);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_proofing_intent == INTENT_ABSOLUTE_COLORIMETRIC)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_proofing_intent_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) INTENT_ABSOLUTE_COLORIMETRIC);
  gtk_widget_show(subitem);
  v->cms_proofing_intent_widget[1] = subitem;

  gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), submenu);


  /* cms gamut check */
  item = gtk_check_menu_item_new_with_label(MENU_ITEM_CMS_GAMUT_CHECK);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  g_signal_connect(G_OBJECT(item), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_check_callback), v);
  gtk_widget_show(item);


  /* gamut alarm color */
  item = gtk_menu_item_new_with_label(MENU_ITEM_CMS_GAMUT_ALARM_COLOR);
  gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  gtk_widget_show(item);

  submenu = gtk_menu_new();

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_COLOR_BLACK);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_gamut_alarm_color == 0)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 0);
  gtk_widget_show(subitem);
  v->cms_gamut_alarm_color_widget[0] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_COLOR_GRAY);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_gamut_alarm_color == 1)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 1);
  gtk_widget_show(subitem);
  v->cms_gamut_alarm_color_widget[1] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_COLOR_WHITE);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_gamut_alarm_color == 2)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 2);
  gtk_widget_show(subitem);
  v->cms_gamut_alarm_color_widget[2] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_COLOR_RED);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_gamut_alarm_color == 3)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 3);
  gtk_widget_show(subitem);
  v->cms_gamut_alarm_color_widget[3] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_COLOR_GREEN);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_gamut_alarm_color == 4)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 4);
  gtk_widget_show(subitem);
  v->cms_gamut_alarm_color_widget[4] = subitem;

  subitem = gtk_check_menu_item_new_with_label(SUBMENU_ITEM_CMS_COLOR_BLUE);
  gtk_menu_shell_append(GTK_MENU_SHELL(submenu), subitem);
  if (v->cms_gamut_alarm_color == 5)
  {
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(subitem), TRUE);
  }
  g_signal_connect(G_OBJECT(subitem), "toggled", G_CALLBACK(xsane_viewer_set_cms_gamut_alarm_color_callback), v);
  g_object_set_data(G_OBJECT(subitem), "Selection", (void *) 5);
  gtk_widget_show(subitem);
  v->cms_gamut_alarm_color_widget[5] = subitem;

  gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), submenu);
 
 return menu;    
}
#endif

/* ---------------------------------------------------------------------------------------------------------------------- */


static int xsane_viewer_read_image_header(Viewer *v)
{
 FILE *infile;
 Image_info image_info;

  /* open imagefile */

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
   return -1;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    DBG(DBG_error, "could not read image header of file %s\n", v->filename);
   return -1;
  }

  if (!image_info.channels) /* == 0 (grayscale) ? */
  {
    image_info.channels = 1; /* we have one color component */
  }

  DBG(DBG_info, "reading image header %s with  geometry: %d x %d x %d, %d channels\n", v->filename,
                 image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);

  /* init color management */
  v->enable_color_management = image_info.enable_color_management;
  if (!image_info.enable_color_management)
  {
    v->cms_enable = FALSE;
  }

  v->cms_function = image_info.cms_function;
  v->cms_intent   = image_info.cms_intent;
  v->cms_bpc      = image_info.cms_bpc;

  if ((v->enable_color_management) && (image_info.reduce_to_lineart))
  {
    v->enable_color_management = FALSE;
    v->cms_enable = FALSE;
  }

  fclose(infile);

 return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void viewer_pixbuf_data_destroy(guchar* pixels, gpointer data) {
  DBG(DBG_proc, "viewer_pixbuf_data_destroy\n");
  free(pixels);
}

/* ---------------------------------------------------------------------------------------------------------------------- */


static int xsane_viewer_read_image(Viewer *v)
{
 unsigned char *cms_row, *row, *src_row, *imgbuf;
 int x, y;
 int last_y;
 long int pos0;
 FILE *infile;
 Image_info image_info;
 char buf[TEXTBUFSIZE];
 double size;
 char *size_unit;
 int width, height;

#ifdef HAVE_LIBLCMS
 cmsHPROFILE hInProfile = NULL;
 cmsHPROFILE hOutProfile = NULL;
 cmsHPROFILE hProofProfile = NULL;
 cmsHTRANSFORM hTransform = NULL;
 int proof = 0;
 char *cms_proof_icm_profile = NULL;
 cmsUInt32Number cms_input_format;
 cmsUInt32Number cms_output_format;
 cmsUInt32Number cms_flags = 0;
#endif

  /* open imagefile */

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
    return -1;
  }

  if (xsane_read_pnm_header(infile, &image_info) != 0)
  {
    DBG(DBG_error, "could not read pnm header of file %s\n", v->filename);
    return -1;
  }

  pos0 = ftell(infile);

  if (!image_info.channels) /* == 0 (grayscale) ? */
  {
    image_info.channels = 1; /* we have one color component */
  }

  DBG(DBG_info, "reading image %s with  geometry: %d x %d x %d, %d channels\n", v->filename,
                 image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);

#ifdef HAVE_LIBLCMS
  /* init color management */

  if ((v->enable_color_management) && (v->cms_enable))
  {
#ifdef HAVE_LIBLCMS1
    cmsErrorAction(LCMS_ERROR_SHOW);
#endif

    if (v->cms_bpc)
    {
      cms_flags |= cmsFLAGS_BLACKPOINTCOMPENSATION;
    }

    if (image_info.channels == 1) /* == 1 (grayscale) */
    {
      if (image_info.depth == 8)
      {
        cms_input_format  = TYPE_GRAY_8;
        cms_output_format = TYPE_GRAY_8;
      }
      else
      {
        cms_input_format  = TYPE_GRAY_16;
        cms_output_format = TYPE_GRAY_8;
      }
    }
    else /* color */
    {
      if (image_info.depth == 8)
      {
        cms_input_format  = TYPE_RGB_8;
        cms_output_format = TYPE_RGB_8;
      }
      else
      {
        cms_input_format  = TYPE_RGB_16;
        cms_output_format = TYPE_RGB_8;
      }
    }

    switch (v->cms_proofing)
    {
      default:
      case 0: /* display */
        proof = 0;
       break;

      case 1: /* proof printer */
        cms_proof_icm_profile  = preferences.printer[preferences.printernr]->icm_profile;
        proof = 1;
       break;

      case 2: /* proof custom proofing */
        cms_proof_icm_profile  = preferences.custom_proofing_icm_profile;
        proof = 1;
       break;
    }

    hInProfile  = cmsOpenProfileFromFile(image_info.icm_profile, "r");
    if (!hInProfile)
    {
     char err_buf[TEXTBUFSIZE];

      /* Length restriction of icm_profile to silence copiler warning. */
      snprintf(err_buf, sizeof(err_buf), "%s\n%s %s: %.*s\n", ERR_CMS_CONVERSION,
               ERR_CMS_OPEN_ICM_FILE, CMS_SCANNER_ICM, (int)(sizeof(err_buf) - 6),
               image_info.icm_profile);
      xsane_back_gtk_error(err_buf, TRUE);
     return -1;
    }

    hOutProfile = cmsOpenProfileFromFile(preferences.display_icm_profile, "r");
    if (!hOutProfile)
    {
     char err_buf[TEXTBUFSIZE];

      cmsCloseProfile(hInProfile);

      snprintf(err_buf, sizeof(err_buf), "%s\n%s %s: %s\n", ERR_CMS_CONVERSION, ERR_CMS_OPEN_ICM_FILE, CMS_DISPLAY_ICM, preferences.display_icm_profile);
      xsane_back_gtk_error(err_buf, TRUE);
     return -1;
    }
      

    if (proof == 0)
    {
      hTransform = cmsCreateTransform(hInProfile, cms_input_format,
                                      hOutProfile, cms_output_format,
                                      v->cms_intent, cms_flags); 
    }
    else /* proof */
    {
      cms_flags |= cmsFLAGS_SOFTPROOFING;

      if (v->cms_gamut_check)
      {
        cms_flags |= cmsFLAGS_GAMUTCHECK;
      }

      hProofProfile = cmsOpenProfileFromFile(cms_proof_icm_profile, "r");
      if (!hProofProfile)
      {
       char err_buf[TEXTBUFSIZE];

        cmsCloseProfile(hInProfile);
        cmsCloseProfile(hOutProfile);

        snprintf(err_buf, sizeof(err_buf), "%s\n%s %s: %s\n", ERR_CMS_CONVERSION, ERR_CMS_OPEN_ICM_FILE, CMS_PROOF_ICM, cms_proof_icm_profile);
        xsane_back_gtk_error(err_buf, TRUE);
       return -1;
      }

      hTransform = cmsCreateProofingTransform(hInProfile, cms_input_format,
                                              hOutProfile, cms_output_format,
                                              hProofProfile,
                                              v->cms_intent, v->cms_proofing_intent, cms_flags); 
    }

    cmsCloseProfile(hInProfile);
    cmsCloseProfile(hOutProfile);
    if (proof)
    {
      cmsCloseProfile(hProofProfile);
    }

    if (!hTransform)
    {
     char err_buf[TEXTBUFSIZE];

      snprintf(err_buf, sizeof(err_buf), "%s\n%s\n", ERR_CMS_CONVERSION, ERR_CMS_CREATE_TRANSFORM);
      xsane_back_gtk_error(err_buf, TRUE);
     return -1;
    }
  }
#endif

  /* open infile */

  if (v->window) /* we already have an existing viewer preview window? */
  {
    gtk_widget_destroy(v->window);
  }

  /* the preview area */
  v->window = gtk_image_new();
  gtk_widget_set_size_request(v->window, (gint) ((double) image_info.image_width * v->zoom), (int) ((double) image_info.image_height * v->zoom));
  gtk_container_add(GTK_CONTAINER(v->viewport), v->window);
  gtk_widget_show(v->window);

  /* get memory for one row of the image */
  src_row = malloc((size_t) (image_info.image_width * image_info.channels * image_info.depth / 8));

  if ((v->enable_color_management) && (v->cms_enable))
  {
    row     = malloc((size_t) ((int)((double) image_info.image_width * v->zoom) * image_info.channels * image_info.depth / 8));
  }
  else
  {
    row     = malloc((size_t) ((int) ((double) image_info.image_width * v->zoom) * image_info.channels));
  }

#ifdef HAVE_LIBLCMS
  if ((v->enable_color_management) && (v->cms_enable))
  {
    cms_row = malloc((size_t) ((int) ((double) image_info.image_width * v->zoom) * image_info.channels));
  }
  else
#endif
  {
    cms_row = row;
  }

  imgbuf = malloc(((size_t) ((double) image_info.image_width * v->zoom) * (size_t) image_info.channels)
                  * (size_t) ((double) image_info.image_height * v->zoom));

  if (!row || !src_row || !cms_row || !imgbuf)
  {
    if (src_row)
    {
      free(src_row);
    }

    if (row)
    {
      free(row);
    }

#ifdef HAVE_LIBLCMS
    /* cms_row is either allocated or the same as row. */
    if (cms_row != row)
    {
      free(cms_row);
    }
#endif

    if (imgbuf)
    {
      free(imgbuf);
    }

    fclose(infile);
    DBG(DBG_error, "could not allocate memory\n");
    return -1;
  }


  last_y = -99999;

  /* read the image from file */
  for (y = 0; y < (int) ((double) image_info.image_height * v->zoom); y++)
  {
    if ((int) ((double) last_y / v->zoom) != (int) ((double) y / v->zoom))
    {
      last_y = y;

      if (image_info.depth == 8) /* 8 bits/pixel */
      {
        if ((fseek(infile, pos0 + (((int) ((double) y / v->zoom)) * image_info.image_width) * image_info.channels, SEEK_SET) != 0) ||
            (fread(src_row, (size_t) image_info.channels, (size_t) image_info.image_width, infile) != image_info.image_width))
        {
          DBG(DBG_warning, "preview image truncated. partially displayed");
          break;
        }

        if (image_info.channels > 1)
        {
          for (x=0; x < (int) ((double) image_info.image_width * v->zoom); x++)
          {
           int xoff = ((int) ((double) x / v->zoom)) * image_info.channels;

            row[3*x+0] = src_row[xoff + 0];
            row[3*x+1] = src_row[xoff + 1];
            row[3*x+2] = src_row[xoff + 2];
          }
        }
        else
        {
          for (x=0; x < (int) ((double) image_info.image_width * v->zoom); x++)
          {
            row[x] = src_row[((int) ((double) x / v->zoom))];
          }
        }
      }
      else if ((!v->enable_color_management) || (!v->cms_enable)) /* 16 bits/pixel => reduce to 8 bits/pixel */
      {
       guint16 *src_row16 = (guint16 *) src_row;

        if ((fseek(infile, pos0 + (((int) ((double) y / v->zoom)) * image_info.image_width) * image_info.channels * 2, SEEK_SET) != 0) ||
            (fread(src_row, (size_t) (2 * image_info.channels), (size_t) image_info.image_width, infile) != image_info.image_width))
        {
          DBG(DBG_warning, "preview image truncated. partially displayed");
          break;
        }

        if (image_info.channels > 1)
        {
          for (x=0; x < (int) ((double) image_info.image_width * v->zoom); x++)
          {
           int xoff = ((int) ((double) x / v->zoom)) * image_info.channels;

            row[3*x+0] = (unsigned char) (src_row16[xoff + 0] / 256);
            row[3*x+1] = (unsigned char) (src_row16[xoff + 1] / 256);
            row[3*x+2] = (unsigned char) (src_row16[xoff + 2] / 256);
          }
        }
        else
        {
          for (x=0; x < (int) ((double) image_info.image_width * v->zoom); x++)
          {
            row[x] = (unsigned char) (src_row16[(int) ((double) x / v->zoom)] / 256);
          }
        }
      }
      else /* 16 bits/pixel with color management enabled, cms does 16->8 conversion */
      {
       guint16 *src_row16 = (guint16 *) src_row;
       guint16 *dst_row16 = (guint16 *) row;

        if ((fseek(infile, pos0 + (((int) ((double) y / v->zoom)) * image_info.image_width) * image_info.channels * 2, SEEK_SET) != 0) ||
            (fread(src_row, (size_t) (2 * image_info.channels), (size_t) image_info.image_width, infile) != image_info.image_width))
        {
          DBG(DBG_warning, "preview image truncated. partially displayed");
          break;
        }

        if (image_info.channels > 1)
        {
          for (x=0; x < (int) ((double) image_info.image_width * v->zoom); x++)
          {
           int xoff = ((int) ((double) x / v->zoom)) * image_info.channels;

            dst_row16[3*x+0] = src_row16[xoff + 0];
            dst_row16[3*x+1] = src_row16[xoff + 1];
            dst_row16[3*x+2] = src_row16[xoff + 2];
          }
        }
        else
        {
          for (x=0; x < (int) ((double) image_info.image_width * v->zoom); x++)
          {
            dst_row16[x] = src_row16[(int) ((double) x / v->zoom)];
          }
        }
      }
    }

#ifdef HAVE_LIBLCMS
    if ((v->enable_color_management) && (v->cms_enable))
    {
      cmsDoTransform(hTransform, row, cms_row, (cmsUInt32Number)((double) image_info.image_width * v->zoom));
    }
#endif
    memcpy(imgbuf + (size_t) y * (size_t) ((double) image_info.image_width * v->zoom) * (size_t) image_info.channels, cms_row,
            ((size_t) ((double) image_info.image_width * v->zoom))* (size_t) image_info.channels);
  }

  GdkPixbuf* pixbuf = gdk_pixbuf_new_from_data(imgbuf, GDK_COLORSPACE_RGB, FALSE, 8, (gint) ((double) image_info.image_width * v->zoom),
                                               (gint) ((double) image_info.image_height * v->zoom),
                                               ((gint) ((double) image_info.image_width * v->zoom)) * image_info.channels,
                                               viewer_pixbuf_data_destroy, NULL);
  gtk_image_set_from_pixbuf(GTK_IMAGE(v->window), pixbuf);
  g_object_unref(pixbuf);

  size = (double) (image_info.image_width * image_info.image_height * image_info.channels);
  if (image_info.depth == 16)
  {
    size *= 2.0f;
  }

  if (image_info.reduce_to_lineart)
  {
    size /= 8.0f;
  }

  size_unit = "B";

  if (size >= 1024 * 1024)
  {
    size /= (1024.0f * 1024.0f);
    size_unit = "MB";
  }
  else if (size >= 1024)
  {
    size /= 1024.0f;
    size_unit = "KB";
  }

  if (image_info.reduce_to_lineart)
  {
    snprintf(buf, sizeof(buf), TEXT_VIEWER_IMAGE_INFO, image_info.image_width, image_info.image_height, 1, image_info.channels, 
             image_info.resolution_x, image_info.resolution_y, size, size_unit);
  }
  else
  {
    snprintf(buf, sizeof(buf), TEXT_VIEWER_IMAGE_INFO, image_info.image_width, image_info.image_height, image_info.depth, image_info.channels,
             image_info.resolution_x, image_info.resolution_y, size, size_unit);
  }
  gtk_label_set_text(GTK_LABEL(v->image_info_label), buf);

  width = (int) ((double) image_info.image_width * v->zoom) + 26;
  height = (int) ((double) image_info.image_height * v->zoom) + 136;

  if (width >= gdk_screen_width())
  {
    width = gdk_screen_width()-1;
  }

  if (height >= gdk_screen_height())
  {
    height = gdk_screen_height()-1;
  }

  if (gtk_widget_get_realized(v->top))
  {
    gtk_window_resize(GTK_WINDOW(v->top), width, height);
  }
  else
  {
    gtk_window_set_default_size(GTK_WINDOW(v->top), width, height);
  }

  free(row);
  free(src_row);
#ifdef HAVE_LIBLCMS
    /* cms_row is either allocated or the same as row. */
    if (cms_row != row)
    {
      free(cms_row);
    }
#endif
  fclose(infile);

#ifdef HAVE_LIBLCMS
  if ((v->enable_color_management) && (v->cms_enable))
  {
    cmsDeleteTransform(hTransform);
  }
#endif

 return 0;
}

#if 0 /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

static int xsane_viewer_read_image(Viewer *v)
{
 unsigned char *row, *src_row;
 int x, y;
 int last_y;
 int nread;
 int pos0;
 FILE *infile;
 Image_info image_info;
 char buf[TEXTBUFSIZE];
 double size;
 char *size_unit;
 int width, height;

  infile = fopen(v->filename, "rb");
  if (!infile)
  {
    DBG(DBG_error, "could not load file %s\n", v->filename);
   return -1;
  }

  xsane_read_pnm_header(infile, &image_info);

  pos0 = ftell(infile);

  if (!image_info.channels) /* == 0 (grayscale) ? */
  {
    image_info.channels = 1; /* we have one color component */
  }

  DBG(DBG_info, "reading image %s with  geometry: %d x %d x %d, %d channels\n", v->filename,
                 image_info.image_width, image_info.image_height, image_info.depth, image_info.channels);
  /* open infile */

  if (v->window) /* we already have an existing viewer preview window? */
  {
    gtk_widget_destroy(v->window);
  }

  /* the preview area */
  if (image_info.channels == 3) /* RGB */
  {
    v->window = gtk_preview_new(GTK_PREVIEW_COLOR);
  }
  else /* grayscale */
  {
    v->window = gtk_preview_new(GTK_PREVIEW_GRAYSCALE);
  }

  gtk_preview_size(GTK_PREVIEW(v->window), image_info.image_width * v->zoom, image_info.image_height * v->zoom);
  gtk_container_add(GTK_CONTAINER(v->viewport), v->window);
  gtk_widget_show(v->window);



  /* get memory for one row of the image */
  src_row = malloc(image_info.image_width * image_info.channels * image_info.depth / 8);
  row = malloc(((int) image_info.image_width * v->zoom) * image_info.channels);

  if (!row || !src_row)
  {
    if (src_row)
    {
      free(src_row);
    }

    if (row)
    {
      free(row);
    }

    fclose(infile);
    DBG(DBG_error, "could not allocate memory\n");
   return -1;
  }


  last_y = -99999;

  /* read the image from file */
  for (y = 0; y < (int) (image_info.image_height * v->zoom); y++)
  {
    if ((int) (last_y / v->zoom) != (int) (y / v->zoom))
    {
      last_y = y;

      if (image_info.depth == 8) /* 8 bits/pixel */
      {
        fseek(infile, pos0 + (((int) (y / v->zoom)) * image_info.image_width) * image_info.channels, SEEK_SET);
        nread = fread(src_row, image_info.channels, image_info.image_width, infile);

        if (image_info.channels > 1)
        {
          for (x=0; x < (int) (image_info.image_width * v->zoom); x++)
          {
           int xoff = ((int) (x / v->zoom)) * image_info.channels;

            row[3*x+0] = src_row[xoff + 0];
            row[3*x+1] = src_row[xoff + 1];
            row[3*x+2] = src_row[xoff + 2];
          }
        }
        else
        {
          for (x=0; x < (int) (image_info.image_width * v->zoom); x++)
          {
            row[x] = src_row[((int) (x / v->zoom))];
          }
        }
      }
      else /* 16 bits/pixel => reduce to 8 bits/pixel */
      {
       guint16 *src_row16 = (guint16 *) src_row;

        fseek(infile, pos0 + (((int) (y / v->zoom)) * image_info.image_width) * image_info.channels * 2, SEEK_SET);
        nread = fread(src_row, 2 * image_info.channels, image_info.image_width, infile);

        if (image_info.channels > 1)
        {
          for (x=0; x < (int) (image_info.image_width * v->zoom); x++)
          {
           int xoff = ((int) (x / v->zoom)) * image_info.channels;

            row[3*x+0] = (unsigned char) (src_row16[xoff + 0] / 256);
            row[3*x+1] = (unsigned char) (src_row16[xoff + 1] / 256);
            row[3*x+2] = (unsigned char) (src_row16[xoff + 2] / 256);
          }
        }
        else
        {
          for (x=0; x < (int) (image_info.image_width * v->zoom); x++)
          {
            row[x] = (unsigned char) (src_row16[(int) (x / v->zoom)] / 256);
          }
        }
      }
    }

    gtk_preview_draw_row(GTK_PREVIEW(v->window), row, 0, y, image_info.image_width * v->zoom);
  }

  gtk_preview_put(GTK_PREVIEW(v->window), v->window->window, v->window->style->black_gc, 0, 0, 0, 0, 
                  image_info.image_width * v->zoom, image_info.image_height * v->zoom);

  size = (double) image_info.image_width * image_info.image_height * image_info.channels;
  if (image_info.depth == 16)
  {
    size *= 2.0;
  }

  if (image_info.reduce_to_lineart)
  {
    size /= 8.0;
  }

  size_unit = "B";

  if (size >= 1024 * 1024)
  {
    size /= (1024.0 * 1024.0);
    size_unit = "MB";
  }
  else if (size >= 1024)
  {
    size /= 1024.0;
    size_unit = "KB";
  }

  if (image_info.reduce_to_lineart)
  {
    snprintf(buf, sizeof(buf), TEXT_VIEWER_IMAGE_INFO, image_info.image_width, image_info.image_height, 1, image_info.channels, 
             image_info.resolution_x, image_info.resolution_y, size, size_unit);
  }
  else
  {
    snprintf(buf, sizeof(buf), TEXT_VIEWER_IMAGE_INFO, image_info.image_width, image_info.image_height, image_info.depth, image_info.channels,
             image_info.resolution_x, image_info.resolution_y, size, size_unit);
  }
  gtk_label_set_text(GTK_LABEL(v->image_info_label), buf);

  width = image_info.image_width * v->zoom + 26;
  height = image_info.image_height * v->zoom + 136;

  if (width >= gdk_screen_width())
  {
    width = gdk_screen_width()-1;
  }

  if (height >= gdk_screen_height())
  {
    height = gdk_screen_height()-1;
  }

  if (GTK_WIDGET_REALIZED(v->top))
  {
    gtk_window_resize(GTK_WINDOW(v->top), width, height);
  }
  else
  {
    gtk_window_set_default_size(GTK_WINDOW(v->top), width, height);
  }

  free(row);
  free(src_row);
  fclose(infile);

 return 0;
}
#endif

/* ---------------------------------------------------------------------------------------------------------------------- */

Viewer *xsane_viewer_new(const char *filename, const char *selection_filetype, int allow_reduction_to_lineart,
                         const char *output_filename, ViewerModification allow_modification, int image_saved)
{
 char buf[TEXTBUFSIZE];
 Viewer *v;
 GtkWidget *vbox, *hbox;
 GtkWidget *menubar, *menubar_item;
 GtkWidget *scrolled_window;
 GtkWidget *zoom_combobox;
 guint i, selection;
#ifdef HAVE_LIBLCMS2
 cmsUInt16Number alarm_codes[cmsMAXCHANNELS];
#endif

  DBG(DBG_proc, "viewer_new(%s)\n", filename);

  /* create viewer structure v */
  v = malloc(sizeof(*v));
  if (!v)
  {
    DBG(DBG_error, "could not allocate memory\n");
    return 0;
  }
  memset(v, 0, sizeof(*v));   

  v->filename = strdup(filename);
  v->undo_filename = NULL;
  v->allow_reduction_to_lineart = allow_reduction_to_lineart;
  v->zoom = 1.0;
  v->image_saved = image_saved;
  v->keep_viewer_pnm_format = FALSE;
  v->allow_modification = allow_modification;
  v->next_viewer = xsane.viewer_list;
#ifdef HAVE_LIBLCMS
  v->enable_color_management = FALSE;
  v->cms_enable = TRUE;
  v->cms_function = XSANE_CMS_FUNCTION_EMBED_SCANNER_ICM_PROFILE;
  v->cms_intent = INTENT_PERCEPTUAL;
  v->cms_proofing = 0; /* display */
  v->cms_proofing_intent = INTENT_ABSOLUTE_COLORIMETRIC;
  v->cms_gamut_check = 0;
  v->cms_gamut_alarm_color = 3; /* red */
#ifdef HAVE_LIBLCMS2
  alarm_codes[0] = (cmsUInt16Number) 255;
  alarm_codes[1] = (cmsUInt16Number) 0;
  alarm_codes[2] = (cmsUInt16Number) 0;
  cmsSetAlarmCodes(alarm_codes);
#else
  cmsSetAlarmCodes(255, 0, 0);
#endif
#endif
  if (selection_filetype)
  {
    v->selection_filetype = strdup(selection_filetype);
  }
  else
  {
    v->selection_filetype = NULL;
  }

  xsane.viewer_list = v;

  if (v->allow_modification != VIEWER_FULL_MODIFICATION)
  {
    v->keep_viewer_pnm_format = TRUE;
    v->last_saved_filename = strdup(output_filename); /* output_filename MUST be defined in this case */
  }

  if (output_filename)
  {
    v->output_filename = strdup(output_filename);

    if (v->image_saved)
    {
      snprintf(buf, sizeof(buf), "%s %s - %s", WINDOW_VIEWER, v->output_filename, xsane.device_text);
    }
    else
    {
      /* add brackets around filename because file is not saved */
      snprintf(buf, sizeof(buf), "%s (%s) - %s", WINDOW_VIEWER, v->output_filename, xsane.device_text);
    }
  }
  else
  {
    snprintf(buf, sizeof(buf), "%s %s", WINDOW_VIEWER, xsane.device_text);
  }

  xsane_viewer_read_image_header(v);

  v->top = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title(GTK_WINDOW(v->top), buf);
  xsane_set_window_icon(v->top, 0);
  xsane_add_main_accel(v->top);
  g_object_set_data(G_OBJECT(v->top), "Viewer", (void *) v);
  g_signal_connect(G_OBJECT(v->top), "delete_event", G_CALLBACK(xsane_viewer_close_callback), NULL);

  /* set the main vbox */
  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(vbox), 0);
  gtk_container_add(GTK_CONTAINER(v->top), vbox);
  gtk_widget_show(vbox);


  /* create the menubar */
  menubar = gtk_menu_bar_new();
  gtk_box_pack_start(GTK_BOX(vbox), menubar, FALSE, FALSE, 0);

  /* "File" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_FILE);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_viewer_file_build_menu(v));
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item); 
  v->file_menu = menubar_item;

  /* "Edit" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_EDIT);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_viewer_edit_build_menu(v));
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item); 
  v->edit_menu = menubar_item;

  /* "Filters" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_FILTERS);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_viewer_filters_build_menu(v));
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item); 
  v->filters_menu = menubar_item;

  /* "Geometry" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_GEOMETRY);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_viewer_geometry_build_menu(v));
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item); 
  v->geometry_menu = menubar_item;

#ifdef HAVE_LIBLCMS
  /* "Color management" submenu: */
  menubar_item = gtk_menu_item_new_with_label(MENU_COLOR_MANAGEMENT);
  gtk_container_add(GTK_CONTAINER(menubar), menubar_item);
  gtk_menu_item_set_submenu(GTK_MENU_ITEM(menubar_item), xsane_viewer_color_management_build_menu(v));
/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_widget_show(menubar_item); 
  v->color_management_menu = menubar_item;
  gtk_widget_set_sensitive(GTK_WIDGET(v->color_management_menu), v->enable_color_management);
#endif

  gtk_widget_show(menubar);

 
  /* set the main hbox */
  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_box_pack_end(GTK_BOX(vbox), hbox, FALSE, FALSE, 5);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 5);
  gtk_widget_show(hbox);
 
 
  /* top hbox for icons */
  v->button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 1);
  gtk_box_set_homogeneous(GTK_BOX(v->button_box), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(v->button_box), 1);
  gtk_box_pack_start(GTK_BOX(vbox), v->button_box, FALSE, FALSE, 0);
  gtk_widget_show(v->button_box);


  /* top hbox for file icons */
  v->file_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(v->file_button_box), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(v->file_button_box), 0);
  gtk_box_pack_start(GTK_BOX(v->button_box), v->file_button_box, FALSE, FALSE, 0);
  gtk_widget_show(v->file_button_box);

  v->save      = xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->file_button_box, save_xpm,      DESC_VIEWER_SAVE,      G_CALLBACK(xsane_viewer_save_callback), v);
  v->ocr       = xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->file_button_box, ocr_xpm,       DESC_VIEWER_OCR,       G_CALLBACK(xsane_viewer_ocr_callback), v);
  v->clone     = xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->button_box, clone_xpm,     DESC_VIEWER_CLONE,     G_CALLBACK(xsane_viewer_clone_callback), v);


  /* top hbox for edit icons */
  v->edit_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(v->edit_button_box), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(v->edit_button_box), 0);
  gtk_box_pack_start(GTK_BOX(v->button_box), v->edit_button_box, FALSE, FALSE, 0);
  gtk_widget_show(v->edit_button_box);

  v->undo      = xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->edit_button_box, undo_xpm,      DESC_VIEWER_UNDO,      G_CALLBACK(xsane_viewer_undo_callback), v);


  /* top hbox for filter icons */
  v->filters_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(v->filters_button_box), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(v->filters_button_box), 0);
  gtk_box_pack_start(GTK_BOX(v->button_box), v->filters_button_box, FALSE, FALSE, 0);
  gtk_widget_show(v->filters_button_box);

  v->despeckle = xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->filters_button_box, despeckle_xpm, DESC_VIEWER_DESPECKLE, G_CALLBACK(xsane_viewer_despeckle_callback), v);
  v->blur      = xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->filters_button_box, blur_xpm,      DESC_VIEWER_BLUR,      G_CALLBACK(xsane_viewer_blur_callback), v);


  /* top hbox for geometry icons */
  v->geometry_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(v->geometry_button_box), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(v->geometry_button_box), 0);
  gtk_box_pack_start(GTK_BOX(v->button_box), v->geometry_button_box, FALSE, FALSE, 0);
  gtk_widget_show(v->geometry_button_box);

  xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->geometry_button_box, scale_xpm,     DESC_VIEWER_SCALE,     G_CALLBACK(xsane_viewer_scale_callback), v);
  xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->geometry_button_box, rotate90_xpm,  DESC_ROTATE90,         G_CALLBACK(xsane_viewer_rotate90_callback), v);
  xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top) , v->geometry_button_box, rotate180_xpm, DESC_ROTATE180,       G_CALLBACK(xsane_viewer_rotate180_callback), v);
  xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->geometry_button_box, rotate270_xpm, DESC_ROTATE270,        G_CALLBACK(xsane_viewer_rotate270_callback), v);
  xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->geometry_button_box, mirror_x_xpm,  DESC_MIRROR_X,         G_CALLBACK(xsane_viewer_mirror_x_callback), v);
  xsane_button_new_with_pixbuf(gtk_widget_get_window(v->top), v->geometry_button_box, mirror_y_xpm,  DESC_MIRROR_Y,         G_CALLBACK(xsane_viewer_mirror_y_callback), v);


  /* "Zoom" submenu: */
  GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
  GtkTreeIter iter;

  selection = 0;

  for (i = 0; i < sizeof(xsane_viewer_zoom) / sizeof(int); i++)
  {
    snprintf(buf, sizeof(buf), "%d %%", xsane_viewer_zoom[i]);
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter, 0, buf, 1, xsane_viewer_zoom[i], -1);
    if (v->zoom*100 == xsane_viewer_zoom[i])
    {
      selection = i;
    }
  }

  zoom_combobox = gtk_combo_box_new_with_model(GTK_TREE_MODEL(store));
  g_object_unref(store);

  xsane_back_gtk_set_tooltip(zoom_combobox, DESC_VIEWER_ZOOM); 

  {
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(zoom_combobox), renderer, TRUE);
    gtk_cell_layout_set_cell_data_func(GTK_CELL_LAYOUT(zoom_combobox), renderer, xsane_col_renderer, GINT_TO_POINTER(0), NULL);
  }

  gtk_combo_box_set_active(GTK_COMBO_BOX(zoom_combobox), (gint) selection);

  g_signal_connect(G_OBJECT(zoom_combobox), "changed", G_CALLBACK(xsane_viewer_zoom_callback), (gpointer) v);

/*  gtk_widget_add_accelerator(menubar_item, "select", xsane.accelerator_group, GDK_KEY_F, 0, GTK_ACCEL_VISIBLE | DEF_GTK_ACCEL_LOCKED); */
  gtk_box_pack_start(GTK_BOX(v->button_box), zoom_combobox, FALSE, FALSE, 0);
  gtk_widget_show(zoom_combobox); 


  scrolled_window = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  gtk_box_pack_start(GTK_BOX(vbox), scrolled_window, TRUE, TRUE, 0);
  gtk_widget_show(scrolled_window);

  /* the viewport */
  v->viewport = gtk_frame_new(/* label */ 0);
  gtk_frame_set_shadow_type(GTK_FRAME(v->viewport), GTK_SHADOW_IN);
  gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(scrolled_window), v->viewport); 
  gtk_widget_show(v->viewport);


  /* image info label */
  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 1);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 1);
  gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);
  gtk_widget_show(hbox);
  v->image_info_label = gtk_label_new("");
  gtk_box_pack_start(GTK_BOX(hbox), v->image_info_label, FALSE, FALSE, 2);
  gtk_widget_show(v->image_info_label);


  if (xsane_viewer_read_image(v)) /* read image and add preview to the viewport */
  {
    /* error */ 
  }
  gtk_widget_show(v->top);

  v->progress_bar = (GtkProgressBar *) gtk_progress_bar_new();
#if 0
  gtk_widget_set_size_request(v->progress_bar, 0, 25);
#endif
  gtk_box_pack_start(GTK_BOX(vbox), (GtkWidget *) v->progress_bar, FALSE, FALSE, 0);
  gtk_progress_set_show_text(GTK_PROGRESS(v->progress_bar), TRUE);
  gtk_progress_set_format_string(GTK_PROGRESS(v->progress_bar), "");
  gtk_widget_show(GTK_WIDGET(v->progress_bar));

  xsane_viewer_set_sensitivity(v, TRUE);

  gtk_widget_set_sensitive(GTK_WIDGET(v->undo), FALSE);
  gtk_widget_set_sensitive(GTK_WIDGET(v->undo_menu_item), FALSE);

 return v;
}

