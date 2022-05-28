/* xsane -- a graphical (X11, gtk) scanner-oriented SANE frontend

   xsane-fax-project.c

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

/* ---------------------------------------------------------------------------------------------------------------------- */

/* ---------------------------------------------------------------------------------------------------------------------- */

/* forward declarations: */

static gint xsane_fax_dialog_delete();
static void xsane_fax_project_browse_filename_callback(GtkWidget *widget, gpointer data);
static void xsane_fax_receiver_changed_callback(GtkWidget *widget, gpointer data);
static void xsane_fax_project_changed_callback(GtkWidget *widget, gpointer data);
static void xsane_fax_fine_mode_callback(GtkWidget *widget);
static void xsane_fax_project_update_project_status();
static void xsane_fax_project_load(void);
static void xsane_fax_project_delete(void);
static void xsane_fax_project_create(void);
static void xsane_fax_entry_move_up_callback(GtkWidget *widget, gpointer list);
static void xsane_fax_entry_move_down_callback(GtkWidget *widget, gpointer list);
static void xsane_fax_entry_rename_callback(GtkWidget *widget, gpointer list);
static void xsane_fax_entry_insert_callback(GtkWidget *widget, gpointer list);
static void xsane_fax_entry_delete_callback(GtkWidget *widget, gpointer list);
static void xsane_fax_show_callback(GtkWidget *widget, gpointer data);
static void xsane_fax_send(void);

/* ---------------------------------------------------------------------------------------------------------------------- */

static gint xsane_fax_dialog_delete()
{
 return TRUE;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_fax_dialog()
{
 GtkWidget *fax_dialog, *fax_scan_vbox, *fax_project_vbox, *hbox, *fax_project_exists_hbox, *button;
 GtkWidget *scrolled_window, *list;
 char buf[64];
 GtkWidget *text;
 GtkWidget *pages_frame;
 GtkWidget *pixmapwidget;
 GdkPixbuf *pixbuf;

  DBG(DBG_proc, "xsane_fax_dialog\n");

  if (xsane.project_dialog) 
  {
    return; /* window already is open */
  }

  /* GTK_WINDOW_TOPLEVEL looks better but does not place it nice*/
  fax_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);

  snprintf(buf, sizeof(buf), "%s %s", xsane.prog_name, WINDOW_FAX_PROJECT);
  gtk_window_set_title(GTK_WINDOW(fax_dialog), buf);
  g_signal_connect(G_OBJECT(fax_dialog), "delete_event", G_CALLBACK(xsane_fax_dialog_delete), NULL);
  xsane_set_window_icon(fax_dialog, 0);
  xsane_add_main_accel(fax_dialog);

  /* set the main vbox */
  fax_scan_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(fax_scan_vbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(fax_scan_vbox), 0);
  gtk_container_add(GTK_CONTAINER(fax_dialog), fax_scan_vbox);
  gtk_widget_show(fax_scan_vbox);

  /* fax project */

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 2);
  gtk_box_pack_start(GTK_BOX(fax_scan_vbox), hbox, FALSE, FALSE, 1);

  xsane_button_new_with_pixbuf(gtk_widget_get_window(xsane.dialog), hbox, fax_xpm, DESC_FAX_PROJECT_BROWSE,
                              G_CALLBACK(xsane_fax_project_browse_filename_callback), NULL);

  text = gtk_entry_new();
  xsane_back_gtk_set_tooltip(text, DESC_FAXPROJECT);
  gtk_entry_set_max_length(GTK_ENTRY(text), 128);
  gtk_entry_set_text(GTK_ENTRY(text), (char *) preferences.fax_project);
  gtk_box_pack_start(GTK_BOX(hbox), text, TRUE, TRUE, 4);
  g_signal_connect(G_OBJECT(text), "changed", G_CALLBACK(xsane_fax_project_changed_callback), NULL);

  xsane.project_entry = text;
  xsane.project_entry_box = hbox;

  gtk_widget_show(text);
  gtk_widget_show(hbox);

  fax_project_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(fax_project_vbox), FALSE);
  gtk_box_pack_start(GTK_BOX(fax_scan_vbox), fax_project_vbox, TRUE, TRUE, 0);
  gtk_widget_show(fax_project_vbox);

  /* fax receiver */

  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 2);
  gtk_box_pack_start(GTK_BOX(fax_project_vbox), hbox, FALSE, FALSE, 1);

  gtk_widget_realize(fax_dialog);

  pixbuf = gdk_pixbuf_new_from_xpm_data(faxreceiver_xpm);
  pixmapwidget = gtk_image_new_from_pixbuf(pixbuf);
  gtk_box_pack_start(GTK_BOX(hbox), pixmapwidget, FALSE, FALSE, 2);
  g_object_unref(pixbuf);

  text = gtk_entry_new();
  xsane_back_gtk_set_tooltip(text, DESC_FAXRECEIVER);
  gtk_entry_set_max_length(GTK_ENTRY(text), 128);
  gtk_box_pack_start(GTK_BOX(hbox), text, TRUE, TRUE, 4);
  g_signal_connect(G_OBJECT(text), "changed", G_CALLBACK(xsane_fax_receiver_changed_callback), NULL);

  xsane.fax_receiver_entry = text;

  gtk_widget_show(pixmapwidget);
  gtk_widget_show(text);
  gtk_widget_show(hbox);

  /* fine mode */
  button = gtk_check_button_new_with_label(RADIO_BUTTON_FINE_MODE);
  xsane_back_gtk_set_tooltip(button, DESC_FAX_FINE_MODE);
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), preferences.fax_fine_mode);
  gtk_box_pack_start(GTK_BOX(fax_project_vbox), button, FALSE, FALSE, 2);
  gtk_widget_show(button);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_fine_mode_callback), NULL);


  /* pages frame */
  pages_frame = gtk_frame_new(TEXT_PAGES);
  gtk_box_pack_start(GTK_BOX(fax_project_vbox), pages_frame, TRUE, TRUE, 2);
  gtk_widget_show(pages_frame);

  scrolled_window = gtk_scrolled_window_new(0, 0);
  gtk_widget_set_size_request(scrolled_window, 200, 100);
  gtk_container_add(GTK_CONTAINER(pages_frame), scrolled_window);
  gtk_widget_show(scrolled_window);

  list = xsane_get_simple_list_treeview();

  gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(scrolled_window), list);

  gtk_widget_show(list);

  xsane.project_list = list;


  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 2);
  gtk_box_pack_start(GTK_BOX(fax_project_vbox), hbox, FALSE, FALSE, 1);

  button = gtk_button_new_with_label(BUTTON_FILE_INSERT);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_entry_insert_callback), list);
  gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_PAGE_SHOW);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_show_callback), list);
  gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_PAGE_RENAME);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_entry_rename_callback), list);
  gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_PAGE_DELETE);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_entry_delete_callback), list);
  gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
  gtk_widget_show(button);

  xsane_button_new_with_pixbuf(gtk_widget_get_window(fax_dialog), hbox, move_up_xpm,   0, G_CALLBACK(xsane_fax_entry_move_up_callback),   list);
  xsane_button_new_with_pixbuf(gtk_widget_get_window(fax_dialog), hbox, move_down_xpm, 0, G_CALLBACK(xsane_fax_entry_move_down_callback), list);

  gtk_widget_show(hbox);

  xsane.project_box = fax_project_vbox;

  /* set the main hbox */
  hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
  xsane_separator_new(fax_project_vbox, 2);
  gtk_box_pack_end(GTK_BOX(fax_scan_vbox), hbox, FALSE, FALSE, 5);
  gtk_container_set_border_width(GTK_CONTAINER(hbox), 5);
  gtk_widget_show(hbox);     


  fax_project_exists_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  gtk_box_set_homogeneous(GTK_BOX(fax_project_exists_hbox), FALSE);
  gtk_box_pack_start(GTK_BOX(hbox), fax_project_exists_hbox, TRUE, TRUE, 0);

  button = gtk_button_new_with_label(BUTTON_SEND_PROJECT);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_send), NULL);
  gtk_box_pack_start(GTK_BOX(fax_project_exists_hbox), button, TRUE, TRUE, 0);
  gtk_widget_show(button);

  button = gtk_button_new_with_label(BUTTON_DELETE_PROJECT);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_project_delete), NULL);
  gtk_box_pack_start(GTK_BOX(fax_project_exists_hbox), button, TRUE, TRUE, 0);
  gtk_widget_show(button);

  gtk_widget_show(fax_project_exists_hbox);
  xsane.project_exists = fax_project_exists_hbox;

  button = gtk_button_new_with_label(BUTTON_CREATE_PROJECT);
  g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_project_create), NULL);
  gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
  xsane.project_not_exists = button;

  /* progress bar */
  xsane.project_progress_bar = (GtkProgressBar *) gtk_progress_bar_new();
  gtk_box_pack_start(GTK_BOX(fax_scan_vbox), (GtkWidget *) xsane.project_progress_bar, FALSE, FALSE, 0);
  gtk_progress_set_show_text(GTK_PROGRESS(xsane.project_progress_bar), TRUE);
  gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), "");
  gtk_widget_show(GTK_WIDGET(xsane.project_progress_bar));


  xsane.project_dialog = fax_dialog;

  xsane_fax_project_load();

  gtk_window_move(GTK_WINDOW(xsane.project_dialog), xsane.project_dialog_posx, xsane.project_dialog_posy);
  gtk_widget_show(fax_dialog);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_project_load()
{
 FILE *projectfile;
 char filename[PATH_MAX];

  DBG(DBG_proc, "xsane_fax_project_load\n");

  if (xsane.fax_status)
  {
    free(xsane.fax_status);
    xsane.fax_status = NULL;
  }

  if (xsane.fax_receiver)
  {
    free(xsane.fax_receiver);
    xsane.fax_receiver = NULL;
  }

  g_signal_handlers_disconnect_by_func(G_OBJECT(xsane.fax_receiver_entry), G_CALLBACK(xsane_fax_receiver_changed_callback), 0);
  GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(xsane.project_list)));
  gtk_list_store_clear(store);

  snprintf(filename, sizeof(filename), "%s/xsane-fax-list", preferences.fax_project);
  projectfile = fopen(filename, "rb"); /* read binary (b for win32) */

  if ((!projectfile) || (feof(projectfile)))
  {
    xsane.fax_status=strdup(TEXT_PROJECT_STATUS_NOT_CREATED);

    snprintf(filename, sizeof(filename), "%s/page-1.pnm", preferences.fax_project);
    xsane.fax_filename=strdup(filename);
    xsane_update_counter_in_filename(&xsane.fax_filename, FALSE, 0, preferences.filename_counter_len); /* correct counter len */

    xsane.fax_receiver=strdup("");
    gtk_entry_set_text(GTK_ENTRY(xsane.fax_receiver_entry), (char *) xsane.fax_receiver);

    gtk_widget_set_sensitive(xsane.project_box, FALSE);
    gtk_widget_hide(xsane.project_exists);
    gtk_widget_show(xsane.project_not_exists);
    gtk_widget_set_sensitive(GTK_WIDGET(xsane.start_button), FALSE); 
  }
  else
  {
    char page[TEXTBUFSIZE];

    int i=0;
    int c=0;
    while ((i<255) && (c != 10) && (c != EOF)) /* first line is fax status */
    {
      c = fgetc(projectfile);
      page[i++] = (char) c;
    }
    page[i-1] = 0;
    if (strchr(page, '@'))
    {
      *strchr(page, '@') = 0;
    }
    xsane.fax_status = strdup(page);

    i=0;
    c=0;
    while ((i<255) && (c != 10) && (c != EOF)) /* second line is receiver phone number or address */
    {
      c = fgetc(projectfile);
      page[i++] = (char) c;
    }
    page[i-1] = 0;

    xsane.fax_receiver=strdup(page);
    gtk_entry_set_text(GTK_ENTRY(xsane.fax_receiver_entry), (char *) xsane.fax_receiver);


    i=0;
    c=0;
    while ((i<255) && (c != 10) && (c != EOF)) /* third line is next fax filename */
    {
      c = fgetc(projectfile);
      page[i++] = (char) c;
    }
    page[i-1] = 0;

    snprintf(filename, sizeof(filename), "%s/%s", preferences.fax_project, page);
    xsane.fax_filename=strdup(filename);

    GtkTreeIter iter;
    guint LineNo=0;

    while (!feof(projectfile))
    {
      i=0;
      c=0;

      while ((i<255) && (c != 10) && (c != EOF))
      {
        c = fgetc(projectfile);
        page[i++] = (char) c;
      }
      page[i-1]=0;

      if (c > 1)
      {
       char *type;
       char *extension;

        extension = strrchr(page, '.');
        if (extension)
        {
          type = extension;
          *extension = 0;
        }
        else
        {
          type = "";
        }
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, page, 1, type, -1);
        GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(xsane.project_list));
        if (!LineNo) gtk_tree_selection_select_iter(selection, &iter);
        ++LineNo;
      }
    }
    gtk_widget_set_sensitive(xsane.project_box, TRUE);
    gtk_widget_show(xsane.project_exists);
    gtk_widget_hide(xsane.project_not_exists);
    gtk_widget_set_sensitive(GTK_WIDGET(xsane.start_button), TRUE); 
  }

  if (projectfile)
  {
    fclose(projectfile);
  }

  g_signal_connect(G_OBJECT(xsane.fax_receiver_entry), "changed", G_CALLBACK(xsane_fax_receiver_changed_callback), NULL);

  gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), _(xsane.fax_status));
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_project_delete()
{
 char file[PATH_MAX];
 GtkTreeView *list = GTK_TREE_VIEW(xsane.project_list);

  DBG(DBG_proc, "xsane_fax_project_delete\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeIter iter;

  gboolean iter_valid = gtk_tree_model_get_iter_first(model, &iter);

  while (iter_valid)
  {
    GValue value_name=G_VALUE_INIT, value_type=G_VALUE_INIT;
    gtk_tree_model_get_value(model, &iter, 0, &value_name);
    gtk_tree_model_get_value(model, &iter, 1, &value_type);
    char *page = strdup(g_value_get_string(&value_name));
    const char *type = g_value_get_string(&value_type);
    xsane_convert_text_to_filename(&page);
    snprintf(file, sizeof(file), "%s/%s%s", preferences.fax_project, page, type);
    remove(file);
    free(page);
    g_value_unset(&value_name);
    g_value_unset(&value_type);
    iter_valid = gtk_tree_model_iter_next(model, &iter);
  }
  snprintf(file, sizeof(file), "%s/xsane-fax-list", preferences.fax_project);
  remove(file);
  snprintf(file, sizeof(file), "%s", preferences.fax_project);
  rmdir(file);

  xsane_fax_project_load();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_project_update_project_status()
{
 FILE *projectfile;
 char filename[PATH_MAX];
 char buf[TEXTBUFSIZE];

  snprintf(filename, sizeof(filename), "%s/xsane-fax-list", preferences.fax_project);
  projectfile = fopen(filename, "r+b"); /* r+ = read and write, position = start of file */

  snprintf(buf, 33, "%s@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@", xsane.fax_status); /* fill 32 characters status line */
  fprintf(projectfile, "%s\n", buf); /* first line is status of mail */

  fclose(projectfile);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

void xsane_fax_project_save()
{
 FILE *projectfile;
 char filename[PATH_MAX];
 GtkTreeView *list = GTK_TREE_VIEW(xsane.project_list);

  DBG(DBG_proc, "xsane_fax_project_save\n");

  umask((mode_t) preferences.directory_umask); /* define new file permissions */    
  mkdir(preferences.fax_project, 0777); /* make sure directory exists */

  snprintf(filename, sizeof(filename), "%s/xsane-fax-list", preferences.fax_project);

  if (xsane_create_secure_file(filename)) /* remove possibly existing symbolic links for security
*/
  {
   char buf[BIGTEXTBUFSIZE]; // size: make C compiler happy

    snprintf(buf, sizeof(buf), "%s %s %s\n", ERR_DURING_SAVE, ERR_CREATE_SECURE_FILE, filename);
    xsane_back_gtk_error(buf, TRUE);
   return; /* error */
  }
  projectfile = fopen(filename, "wb"); /* write binary (b for win32) */

  if (!projectfile)
  {
    xsane_back_gtk_error(ERR_CREATE_FAX_PROJECT, TRUE);

   return;
  }

  if (xsane.fax_status)
  {
   char buf[TEXTBUFSIZE];

    snprintf(buf, 33, "%s@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@", xsane.fax_status); /* fill 32 characters status line */
    fprintf(projectfile, "%s\n", buf); /* first line is status of mail */
    gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), _(xsane.fax_status));
    xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);
  }
  else
  {
    fprintf(projectfile, "                                \n"); /* no mail status */
    gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), "");
    xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);
  }

  if (xsane.fax_receiver)
  {
    fprintf(projectfile, "%s\n", xsane.fax_receiver); /* first line is receiver phone number or address */
  }
  else
  {
    fprintf(projectfile, "\n");
  }

  if (xsane.fax_filename)
  {
    fprintf(projectfile, "%s\n", strrchr(xsane.fax_filename, '/')+1); /* second line is next fax filename */
  }
  else
  {
    fprintf(projectfile, "\n");
  }

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeIter iter;
  gboolean iter_valid = gtk_tree_model_get_iter_first(model, &iter);

  while (iter_valid)
  {
    GValue value_data=G_VALUE_INIT;
    GValue value_type=G_VALUE_INIT;
    gtk_tree_model_get_value(model, &iter, 0, &value_data);
    gtk_tree_model_get_value(model, &iter, 1, &value_type);
    const char *page = g_value_get_string(&value_data);
    const char *type = g_value_get_string(&value_type);
    fprintf(projectfile, "%s%s\n", page, type);
    g_value_unset(&value_data);
    g_value_unset(&value_type);
    iter_valid = gtk_tree_model_iter_next(model, &iter);
  }
  fclose(projectfile);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_project_create()
{
  DBG(DBG_proc, "xsane_fax_project_create\n");

  if (strlen(preferences.fax_project))
  {
    if (xsane.fax_status)
    {
      free(xsane.fax_status);
    }
    xsane.fax_status = strdup(TEXT_PROJECT_STATUS_CREATED);
    xsane_fax_project_save();
    xsane_fax_project_load();
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_receiver_changed_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_fax_receiver_changed_callback\n");

  if (xsane.fax_status)
  {
    free(xsane.fax_status);
  }
  xsane.fax_status = strdup(TEXT_PROJECT_STATUS_CHANGED);

  if (xsane.fax_receiver)
  {
    free((void *) xsane.fax_receiver);
  }
  xsane.fax_receiver = strdup(gtk_entry_get_text(GTK_ENTRY(widget)));

  xsane_fax_project_save();

  gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), _(xsane.fax_status));
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);
}

/* ----------------------------------------------------------------------------------------------------------------- */

void xsane_fax_project_set_filename(const gchar *filename)
{
  g_signal_handlers_block_by_func(G_OBJECT(xsane.project_entry), G_CALLBACK(xsane_fax_project_changed_callback), NULL);
  gtk_entry_set_text(GTK_ENTRY(xsane.project_entry), (char *) filename); /* update filename in entry */
  gtk_editable_set_position(GTK_EDITABLE(xsane.project_entry), (gint) strlen(filename)); /* set cursor to right position of filename */

  g_signal_handlers_unblock_by_func(G_OBJECT(xsane.project_entry), G_CALLBACK(xsane_fax_project_changed_callback), NULL);
}

/* ----------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_project_browse_filename_callback(GtkWidget *widget, gpointer data)
{
 char filename[PATH_MAX];
 char windowname[TEXTBUFSIZE];

  DBG(DBG_proc, "xsane_fax_project_browse_filename_callback\n");

  xsane_set_sensitivity(FALSE);

  if (preferences.fax_project) /* make sure a correct filename is defined */
  {
    strncpy(filename, preferences.fax_project, sizeof(filename));
    filename[sizeof(filename) - 1] = '\0';
  }
  else /* no filename given, take standard filename */
  {
    strcpy(filename, OUT_FILENAME);
  }

  snprintf(windowname, sizeof(windowname), "%s %s %s", xsane.prog_name, WINDOW_FAX_PROJECT_BROWSE, xsane.device_text);

  umask((mode_t) preferences.directory_umask); /* define new file permissions */
  if (!xsane_back_gtk_get_filename(windowname, filename, sizeof(filename), filename, NULL, NULL, XSANE_FILE_CHOOSER_ACTION_SELECT_PROJECT, FALSE, 0, 0))
  {

    if (preferences.fax_project)
    {
      free((void *) preferences.fax_project);
    }

    preferences.fax_project = strdup(filename);

    xsane_set_sensitivity(TRUE);
    xsane_fax_project_set_filename(filename);

    xsane_fax_project_load();
  }
  else
  {
    xsane_set_sensitivity(TRUE);
  }
  umask(XSANE_DEFAULT_UMASK); /* define new file permissions */

}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_project_changed_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_fax_project_changed_callback\n");

  if (preferences.fax_project)
  {
    free((void *) preferences.fax_project);
  }
  preferences.fax_project = strdup(gtk_entry_get_text(GTK_ENTRY(widget)));

  xsane_fax_project_load();
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_fine_mode_callback(GtkWidget * widget)
{
  DBG(DBG_proc, "xsane_fax_fine_mode_callback\n");

  preferences.fax_fine_mode = (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget)));
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_entry_move_up_callback(GtkWidget *widget, gpointer data)
{
 GtkTreeView *list = GTK_TREE_VIEW(data);

  DBG(DBG_proc, "xsane_fax_entry_move_up\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeSelection *selection = gtk_tree_view_get_selection(list);
  GtkTreeIter iter, piter;
  gboolean selection_valid = gtk_tree_selection_get_selected(selection, NULL, &iter);
  if (!selection_valid) return;
  // gboolean previous_item = gtk_tree_model_iter_previous(GTK_TREE_MODEL(model), &piter); // does not exist in gtk2
  gboolean previous_item = xsane_get_previous_iter(model, &iter, &piter);
  if (!previous_item) return;
  // gtk_list_store_swap(GTK_LIST_STORE(model), &iter, &piter); // not working
  GValue  val[2] = {G_VALUE_INIT, G_VALUE_INIT};
  GValue pval[2] = {G_VALUE_INIT, G_VALUE_INIT};
  int columns[2] = {0, 1};

  gtk_tree_model_get_value(model,  &iter, 0, &val[0]);
  gtk_tree_model_get_value(model,  &iter, 1, &val[1]);
  gtk_tree_model_get_value(model, &piter, 0, &pval[0]);
  gtk_tree_model_get_value(model, &piter, 1, &pval[1]);

  gtk_list_store_set_valuesv(GTK_LIST_STORE(model), &iter,   columns, pval, 2);
  gtk_list_store_set_valuesv(GTK_LIST_STORE(model), &piter,  columns, val,  2);

  g_value_unset(&val[0]);  g_value_unset(&val[1]);
  g_value_unset(&pval[0]); g_value_unset(&pval[1]);

  gtk_tree_selection_select_iter(selection, &piter);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_entry_move_down_callback(GtkWidget *widget, gpointer data)
{
 GtkTreeView *list = GTK_TREE_VIEW(data);

  DBG(DBG_proc, "xsane_fax_entry_move_down\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeSelection *selection = gtk_tree_view_get_selection(list);
  GtkTreeIter iter, niter;
  gboolean selection_valid = gtk_tree_selection_get_selected(selection, NULL, &iter);
  if (!selection_valid) return;
  niter = iter;
  gboolean next_item = gtk_tree_model_iter_next(model, &niter);
  if (!next_item) return;
  // gtk_list_store_swap(GTK_LIST_STORE(model), &iter, &niter); // not working
  GValue  val[2] = {G_VALUE_INIT, G_VALUE_INIT};
  GValue pval[2] = {G_VALUE_INIT, G_VALUE_INIT};
  int columns[2] = {0, 1};

  gtk_tree_model_get_value(model,  &iter, 0, &val[0]);
  gtk_tree_model_get_value(model,  &iter, 1, &val[1]);
  gtk_tree_model_get_value(model, &niter, 0, &pval[0]);
  gtk_tree_model_get_value(model, &niter, 1, &pval[1]);

  gtk_list_store_set_valuesv(GTK_LIST_STORE(model), &iter,   columns, pval, 2);
  gtk_list_store_set_valuesv(GTK_LIST_STORE(model), &niter,  columns, val,  2);

  g_value_unset(&val[0]);  g_value_unset(&val[1]);
  g_value_unset(&pval[0]); g_value_unset(&pval[1]);

  gtk_tree_selection_select_iter(selection, &niter);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

int xsane_fax_entry_rename;

static void xsane_fax_entry_rename_button_callback(GtkWidget *widget, gpointer data)
{
  DBG(DBG_proc, "xsane_fax_entry_rename\n");

  xsane_fax_entry_rename = GPOINTER_TO_INT(data);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_entry_rename_callback(GtkWidget *widget, gpointer data)
{
 GtkTreeView *list = GTK_TREE_VIEW(data);
 char *oldpage;
 char *newpage;

  DBG(DBG_proc, "xsane_fax_entry_rename_callback\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeSelection *selection = gtk_tree_view_get_selection(list);
  GtkTreeIter iter;
  gboolean selection_valid = gtk_tree_selection_get_selected(selection, NULL, &iter);

  if (selection_valid)
  {
   GtkWidget *rename_dialog;
   GtkWidget *text;
   GtkWidget *button;
   GtkWidget *vbox, *hbox;
   char filename[PATH_MAX]; 

    GValue  val_data = G_VALUE_INIT, val_type = G_VALUE_INIT;
    gtk_tree_model_get_value(model,  &iter, 0, &val_data);
    gtk_tree_model_get_value(model,  &iter, 1, &val_type);
    oldpage = strdup(g_value_get_string(&val_data));
    char *type    = strdup(g_value_get_string(&val_type));
    g_value_unset(&val_data);
    g_value_unset(&val_type);

    xsane_set_sensitivity(FALSE);

    rename_dialog = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    xsane_set_window_icon(rename_dialog, 0);

    /* set the main vbox */
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_box_set_homogeneous(GTK_BOX(vbox), FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);
    gtk_container_add(GTK_CONTAINER(rename_dialog), vbox);
    gtk_widget_show(vbox);

    /* set the main hbox */
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_box_pack_end(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);
    gtk_container_set_border_width(GTK_CONTAINER(hbox), 0);
    gtk_widget_show(hbox); 

    gtk_window_set_position(GTK_WINDOW(rename_dialog), GTK_WIN_POS_CENTER);
    gtk_window_set_resizable(GTK_WINDOW(rename_dialog), FALSE);
    snprintf(filename, sizeof(filename), "%s %s", xsane.prog_name, WINDOW_FAX_RENAME);
    gtk_window_set_title(GTK_WINDOW(rename_dialog), filename);
    g_signal_connect(G_OBJECT(rename_dialog), "delete_event", G_CALLBACK(xsane_fax_entry_rename_button_callback), GINT_TO_POINTER(-1));
    gtk_widget_show(rename_dialog);

    text = gtk_entry_new();
    xsane_back_gtk_set_tooltip(text, DESC_FAXPAGENAME);
    gtk_entry_set_max_length(GTK_ENTRY(text), 64);
    gtk_entry_set_text(GTK_ENTRY(text), oldpage);
    gtk_widget_set_size_request(text, 300, -1);
    gtk_box_pack_start(GTK_BOX(vbox), text, TRUE, TRUE, 4);
    gtk_widget_show(text);


    button = gtk_button_new_with_label(dgettext( "gtk30", "_Cancel"));
    g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_entry_rename_button_callback), GINT_TO_POINTER(-1));
    gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
    gtk_widget_show(button);


    button = gtk_button_new_with_label(dgettext( "gtk30", "_OK"));
    g_signal_connect(G_OBJECT(button), "clicked", G_CALLBACK(xsane_fax_entry_rename_button_callback), GINT_TO_POINTER(1));
    gtk_box_pack_start(GTK_BOX(hbox), button, TRUE, TRUE, 0);
    gtk_widget_show(button);


    xsane_fax_entry_rename = 0;

    while (xsane_fax_entry_rename == 0)
    {
      while (gtk_events_pending())
      {
        gtk_main_iteration();
      }
    }

    newpage = strdup(gtk_entry_get_text(GTK_ENTRY(text)));

    if (xsane_fax_entry_rename == 1)
    {
      gtk_list_store_set(GTK_LIST_STORE(model),  &iter, 0, newpage, 1, newpage,  -1);

      xsane_convert_text_to_filename(&oldpage);
      xsane_convert_text_to_filename(&newpage);

      char oldfile[PATH_MAX];
      char newfile[PATH_MAX];
      snprintf(oldfile, sizeof(oldfile), "%s/%s%s", preferences.fax_project, oldpage, type);
      snprintf(newfile, sizeof(newfile), "%s/%s%s", preferences.fax_project, newpage, type);

      rename(oldfile, newfile);

      xsane_fax_project_save();
    }

    free(oldpage);
    free(newpage);
    free(type);



    gtk_widget_destroy(rename_dialog);

    xsane_set_sensitivity(TRUE);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_entry_insert_callback(GtkWidget *widget, gpointer data)
{
 GtkTreeView *list = GTK_TREE_VIEW(data);
 char filename[PATH_MAX];
 char windowname[TEXTBUFSIZE];

  DBG(DBG_proc, "xsane_fax_entry_insert_callback\n");

  xsane_set_sensitivity(FALSE);

  snprintf(windowname, sizeof(windowname), "%s %s %s", xsane.prog_name, WINDOW_FAX_INSERT, preferences.fax_project);
  filename[0] = 0;

  umask((mode_t) preferences.directory_umask); /* define new file permissions */

  if (!xsane_back_gtk_get_filename(windowname, filename, sizeof(filename), filename, NULL, NULL,
								   XSANE_FILE_CHOOSER_ACTION_OPEN, FALSE,
								   XSANE_FILE_FILTER_ALL | XSANE_FILE_FILTER_IMAGES, XSANE_FILE_FILTER_IMAGES)) /* filename is selected */
  {
   FILE *sourcefile;

    sourcefile = fopen(filename, "rb"); /* read binary (b for win32) */
    if (sourcefile) /* file exists */
    {
     char buf[BIGTEXTBUFSIZE];

      if (fgets(buf, sizeof(buf), sourcefile))
      {
		if (!strncmp("%!PS", buf, 4))
		{
		 FILE *destfile;
		 char destpath[PATH_MAX];
		 char *destfilename;
		 char destfiletype[TEXTBUFSIZE];
		 char *extension;

		  destfilename = strdup(strrchr(filename, '/')+1);
		  extension = strrchr(destfilename, '.');
		  if (extension)
		  {
		        strcpy(destfiletype, extension); // size is sufficient (>>PATH_MAX)
			*extension = 0;
		  }
		  else
		  {
			destfiletype[0] = 0;
		  }

		  snprintf(destpath, sizeof(destpath), "%s/%s%s", preferences.fax_project, destfilename, destfiletype);
		  /* copy file to project directory */
		  if (xsane_create_secure_file(destpath)) /* remove possibly existing symbolic links for security  */
		  {
			fclose(sourcefile);
			free(destfilename);

			snprintf(buf, sizeof(buf), "%s %s %s\n", ERR_DURING_SAVE, ERR_CREATE_SECURE_FILE, destpath);
			xsane_back_gtk_error(buf, TRUE);
		    return; /* error */
		  }

		  destfile = fopen(destpath, "wb"); /* write binary (b for win32) */

		  if (destfile) /* file is created */
		  {
			int copyOK = TRUE;

			fprintf(destfile, "%s", buf);

                        while (fgets(buf, sizeof(buf), sourcefile))
                        {
			        fprintf(destfile, "%s", buf);
                        }
                        if (!feof(sourcefile))
                        {
			      copyOK = FALSE;
                        }

			fclose(destfile);

			if (copyOK)
			{
			  /* add filename to fax page list */
			  GtkTreeModel *model = gtk_tree_view_get_model(list);
			  GtkTreeIter iter;
			  gtk_list_store_append(GTK_LIST_STORE(model), &iter);
			  gtk_list_store_set(GTK_LIST_STORE(model), &iter, 0, destfilename, 1, destfiletype, -1);
			  GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(list));
			  gtk_tree_selection_select_iter(selection, &iter);
			  xsane_update_counter_in_filename(&xsane.fax_filename, TRUE, 1, preferences.filename_counter_len);
			  xsane_fax_project_save();
			}
			else
			{
				snprintf(buf, sizeof(buf), "%s %s", ERR_FILE_READ_FAIL, filename);
				xsane_back_gtk_decision(ERR_HEADER_ERROR, error_xpm, buf, BUTTON_OK, NULL, TRUE /* wait */);
			}
		  }
		  else /* file could not be created */
		  {
			snprintf(buf, sizeof(buf), "%s %s", ERR_OPEN_FAILED, filename);
			xsane_back_gtk_decision(ERR_HEADER_ERROR, error_xpm, buf, BUTTON_OK, NULL, TRUE /* wait */);
		  }

		  free(destfilename);
		}
		else
		{
		  snprintf(buf, sizeof(buf), ERR_FILE_NOT_POSTSCRIPT, filename);
		  xsane_back_gtk_decision(ERR_HEADER_ERROR, error_xpm, buf, BUTTON_OK, NULL, TRUE /* wait */);
		}
      }
      else
      {
		  snprintf(buf, sizeof(buf), ERR_FILE_READ_FAIL, filename);
		  xsane_back_gtk_decision(ERR_HEADER_ERROR, error_xpm, buf, BUTTON_OK, NULL, TRUE /* wait */);
      }

      fclose(sourcefile);
    } 
    else
    {
     char buf[TEXTBUFSIZE];
      snprintf(buf, sizeof(buf), ERR_FILE_NOT_EXISTS, filename);
      xsane_back_gtk_decision(ERR_HEADER_ERROR, error_xpm, buf, BUTTON_OK, NULL, TRUE /* wait */);
    }
  }

  umask(XSANE_DEFAULT_UMASK); /* define new file permissions */    

  xsane_set_sensitivity(TRUE);
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_entry_delete_callback(GtkWidget *widget, gpointer data)
{
 GtkTreeView *list = GTK_TREE_VIEW(data);

  DBG(DBG_proc, "xsane_fax_entry_delete_callback\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeSelection *selection = gtk_tree_view_get_selection(list);
  GtkTreeIter iter, piter, niter;
  gboolean selection_valid = gtk_tree_selection_get_selected(selection, NULL, &iter);

  if (selection_valid)
  {
    GValue  val_data = G_VALUE_INIT, val_type = G_VALUE_INIT;

    gtk_tree_model_get_value(model,  &iter, 0, &val_data);
    gtk_tree_model_get_value(model,  &iter, 1, &val_type);

    char *page = strdup(g_value_get_string(&val_data));
    char *type = strdup(g_value_get_string(&val_type));
    g_value_unset(&val_data);
    g_value_unset(&val_type);

    xsane_convert_text_to_filename(&page);

    char filename[PATH_MAX];
    snprintf(filename, sizeof(filename), "%s/%s%s", preferences.fax_project, page, type);
    free(page);
    free(type);
    remove(filename);

    piter = iter;
    gboolean previous = xsane_get_previous_iter(model, &iter, &piter);
    niter = iter;
    gboolean NextExists = gtk_tree_model_iter_next(model, &niter);
    gtk_list_store_remove(GTK_LIST_STORE(model), &iter);
    if (NextExists) {
      gtk_tree_selection_select_iter(selection, &niter);
    } else if (previous) {
      gtk_tree_selection_select_iter(selection, &piter);
    }

    xsane_fax_project_save();
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_show_callback(GtkWidget *widget, gpointer data)
{
 GtkTreeView *list = GTK_TREE_VIEW(data);

  DBG(DBG_proc, "xsane_fax_entry_show_callback\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeSelection *selection = gtk_tree_view_get_selection(list);
  GtkTreeIter iter;
  gboolean selection_valid = gtk_tree_selection_get_selected(selection, NULL, &iter);

  if (selection_valid)
  {
    GValue  val_data = G_VALUE_INIT, val_type = G_VALUE_INIT;

    gtk_tree_model_get_value(model,  &iter, 0, &val_data);
    gtk_tree_model_get_value(model,  &iter, 1, &val_type);

    char *page = strdup(g_value_get_string(&val_data));
    char *type = strdup(g_value_get_string(&val_type));
    g_value_unset(&val_data);
    g_value_unset(&val_type);

    xsane_convert_text_to_filename(&page);

    char filename[PATH_MAX];
    snprintf(filename, sizeof(filename), "%s/%s%s", preferences.fax_project, page, type);

    if (!strncmp(type, ".pnm", 4))
    {
      /* when we do not allow any modification then we can work with the original file */
      /* so we do not have to copy the image into a dummy file here! */

      xsane_viewer_new(filename, NULL, FALSE, filename, VIEWER_NO_MODIFICATION, IMAGE_SAVED);
    }
    else if (!strncmp(type, ".ps", 3))
    {
     char *arg[100];
     int argnr;
     pid_t pid;

      argnr = xsane_parse_options(preferences.fax_viewer, (const char **)arg);
      arg[argnr++] = filename;
      arg[argnr] = 0;

      pid = fork();

      if (pid == 0) /* new process */
      {
       FILE *ipc_file = NULL;

        if (xsane.ipc_pipefd[0])
        {
          close(xsane.ipc_pipefd[0]); /* close reading end of pipe */
          ipc_file = fdopen(xsane.ipc_pipefd[1], "w");
        }

        DBG(DBG_info, "trying to change user id fo new subprocess:\n");
        DBG(DBG_info, "old effective uid = %d\n", (int) geteuid());
        if (!setuid(getuid()))
        {
		  DBG(DBG_info, "new effective uid = %d\n", (int) geteuid());

		  execvp(arg[0], arg); /* does not return if successfully */
		  DBG(DBG_error, "%s %s\n", ERR_FAILED_EXEC_FAX_VIEWER, preferences.fax_viewer);
        }
		else
		{
		  DBG(DBG_error, "%s %s\n", ERR_FAILED_PRIV_FAX_VIEWER, preferences.fax_viewer);
		}

        /* send error message via IPC pipe to parent process */
        if (ipc_file)
        {
          fprintf(ipc_file, "%s %s:\n%s", ERR_FAILED_EXEC_FAX_VIEWER, preferences.fax_viewer, strerror(errno));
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

    free(page);
    free(type);
  }
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static int xsane_fax_convert_pnm_to_ps(const char *source_filename, const char *fax_filename)
{
 FILE *infile;
 Image_info image_info;
 char buf[BIGTEXTBUFSIZE];		// size: make compiler happy
 int cancel_save;

  /* open progressbar */
  snprintf(buf, sizeof(buf), "%s - %s", PROGRESS_CONVERTING_DATA, source_filename);
  gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), buf);
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);

  while (gtk_events_pending())
  {
    DBG(DBG_info, "calling gtk_main_iteration\n");
    gtk_main_iteration();
  }

  infile = fopen(source_filename, "rb"); /* read binary (b for win32) */
  if (infile != 0)
  {
    if (xsane_read_pnm_header(infile, &image_info) != 0)
    {
      DBG(DBG_error, "failed to reader pnm header of %s\n", source_filename);
      return 1;
    }

    umask((mode_t) preferences.image_umask); /* define image file permissions */   
    FILE *outfile = fopen(fax_filename, "wb"); /* b = binary mode for win32 */
    umask(XSANE_DEFAULT_UMASK); /* define new file permissions */   
    if (outfile != 0)
    {
     double imagewidth, imageheight;

      imagewidth  = 72.0 * (double) image_info.image_width /image_info.resolution_x; /* width in 1/72 inch */
      imageheight = 72.0 * (double) image_info.image_height/image_info.resolution_y; /* height in 1/72 inch */

      DBG(DBG_info, "imagewidth  = %f 1/72 inch\n", imagewidth);
      DBG(DBG_info, "imageheight = %f 1/72 inch\n", imageheight);

      xsane_save_ps(outfile, infile,
                    &image_info,
                    imagewidth, imageheight,
                    (int) (preferences.fax_leftoffset   * 72.0/MM_PER_INCH), /* paper_left_margin */
                    (int) (preferences.fax_bottomoffset * 72.0/MM_PER_INCH), /* paper_bottom_margin */
                    (int) (preferences.fax_width  * 72.0/MM_PER_INCH), /* paper_width */
                    (int) (preferences.fax_height * 72.0/MM_PER_INCH), /* paper_height */
                    0 /* portrait top left */,
                    preferences.fax_ps_flatedecoded, /* use ps level 3 zlib compression */
                    NULL, /* hTransform */
		    0 /* do not apply ICM profile */,
		    0, NULL, /* no CSA */
		    0, NULL, 0, /* no CRD */
		    0, /* intent */
                    xsane.project_progress_bar,
                    &cancel_save);
      fclose(outfile);
    }
    else
    {
      DBG(DBG_info, "open of faxfile `%s'failed : %s\n", fax_filename, strerror(errno));

      snprintf(buf, sizeof(buf), "%s `%s': %s", ERR_OPEN_FAILED, fax_filename, strerror(errno));
      xsane_back_gtk_error(buf, TRUE);
    }

    fclose(infile);
  }
  else
  {
    DBG(DBG_info, "open of faxfile `%s'failed : %s\n", source_filename, strerror(errno));

    snprintf(buf, sizeof(buf), "%s `%s': %s", ERR_OPEN_FAILED, source_filename, strerror(errno));
    xsane_back_gtk_error(buf, TRUE);
  }

  gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), "");
  xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);

  while (gtk_events_pending())
  {
    DBG(DBG_info, "calling gtk_main_iteration\n");
    gtk_main_iteration();
  }

 return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------- */

static void xsane_fax_send()
{
 GtkTreeView *list = GTK_TREE_VIEW(xsane.project_list);
 pid_t pid;

  DBG(DBG_proc, "xsane_fax_send\n");

  GtkTreeModel *model = gtk_tree_view_get_model(list);
  GtkTreeIter iter;

  gboolean iter_valid = gtk_tree_model_get_iter_first(model, &iter);

  if (iter_valid)
  {
    const char *fax_type=".ps";

    if (!xsane_front_gtk_option_defined(xsane.fax_receiver))
    {
      char buf[TEXTBUFSIZE];
      snprintf(buf, sizeof(buf), "%s\n", ERR_SENDFAX_RECEIVER_MISSING);
      xsane_back_gtk_error(buf, TRUE);
      return;
    }

    xsane_set_sensitivity(FALSE);
    /* gtk_widget_set_sensitive(xsane.project_dialog, FALSE); */

    char *arg[1000];
    int argnr = xsane_parse_options(preferences.fax_command, (const char **)arg);

    if (preferences.fax_fine_mode) /* fine mode */
    {
      if (xsane_front_gtk_option_defined(preferences.fax_fine_option))
      {
        arg[argnr++] = strdup(preferences.fax_fine_option);
      }
    }
    else /* normal mode */
    {
      if (xsane_front_gtk_option_defined(preferences.fax_normal_option))
      {
        arg[argnr++] = strdup(preferences.fax_normal_option);
      }
    }

    if (xsane_front_gtk_option_defined(preferences.fax_receiver_option))
    {
      arg[argnr++] = strdup(preferences.fax_receiver_option);
    }
    arg[argnr++] = strdup(xsane.fax_receiver);

    if (xsane_front_gtk_option_defined(preferences.fax_postscript_option))
    {
      arg[argnr++] = strdup(preferences.fax_postscript_option);
    }

    while ((iter_valid) && (argnr<999))	/* add pages to options */
    {
      GValue value_data=G_VALUE_INIT;
      GValue value_type=G_VALUE_INIT;
      gtk_tree_model_get_value(model, &iter, 0, &value_data);
      gtk_tree_model_get_value(model, &iter, 1, &value_type);
      char *page = strdup(g_value_get_string(&value_data));
      char *type = strdup(g_value_get_string(&value_type));
      g_value_unset(&value_data);
      g_value_unset(&value_type);

      xsane_convert_text_to_filename(&page);

      char source_filename[PATH_MAX];
      snprintf(source_filename, sizeof(source_filename), "%s/%s%s", preferences.fax_project, page, type);

      char fax_filename[PATH_MAX];
      snprintf(fax_filename, sizeof(fax_filename), "%s/%s-fax%s", preferences.fax_project, page, fax_type);
      if (xsane_create_secure_file(fax_filename)) /* remove possibly existing symbolic links for security */
      {
       char err_buf[BIGTEXTBUFSIZE]; // size: make c compiler happy

        free(type);
        free(page);
        for (int i=0; i<argnr; i++)
        {
          free(arg[i]);
        }

        snprintf(err_buf, sizeof(err_buf), "%s %s %s\n", ERR_DURING_SAVE, ERR_CREATE_SECURE_FILE, fax_filename);
        xsane_back_gtk_error(err_buf, TRUE);
       return; /* error */
      }

      if (!strncmp(type, ".pnm", 4))
      {
        DBG(DBG_info, "converting %s to %s\n", source_filename, fax_filename);
        xsane_fax_convert_pnm_to_ps(source_filename, fax_filename);
      }
      else if (!strncmp(type, ".ps", 3))
      {
       int cancel_save = 0;
        xsane_copy_file_by_name(fax_filename, source_filename, xsane.project_progress_bar, &cancel_save);
      }
      arg[argnr++] = strdup(fax_filename);
      free(page);
      free(type);
      iter_valid = gtk_tree_model_iter_next(model, &iter);
    }

    arg[argnr] = 0;

    pid = fork();

    if (pid == 0) /* new process */
    {
     FILE *ipc_file = NULL;

      if (xsane.ipc_pipefd[0])
      {
        close(xsane.ipc_pipefd[0]); /* close reading end of pipe */
        ipc_file = fdopen(xsane.ipc_pipefd[1], "w");
      }

      DBG(DBG_info, "trying to change user id for new subprocess:\n");
      DBG(DBG_info, "old effective uid = %d\n", (int ) geteuid());
      if (!setuid(getuid()))
      {
            DBG(DBG_info, "new effective uid = %d\n", (int) geteuid());

            execvp(arg[0], arg); /* does not return if successfully */
            DBG(DBG_error, "%s %s\n", ERR_FAILED_EXEC_FAX_CMD, preferences.fax_command);
      }
      else
      {
            DBG(DBG_error, "%s %s\n", ERR_FAILED_PRIV_FAX_CMD, preferences.fax_command);
      }

      /* send error message via IPC pipe to parent process */
      if (ipc_file)
      {
        fprintf(ipc_file, "%s %s:\n%s", ERR_FAILED_EXEC_FAX_CMD, preferences.fax_command, strerror(errno));
        fflush(ipc_file); /* make sure message is displayed */
        fclose(ipc_file);
      }

      _exit(0); /* do not use exit() here! otherwise gtk gets in trouble */
    }
    else /* parent process */
    {
      xsane_front_gtk_add_process_to_list(pid); /* add pid to child process list */
    }

    for (int i=0; i<argnr; i++)
    {
      free(arg[i]);
    }

    if (xsane.fax_status)
    {
      free(xsane.fax_status);
    }
    xsane.fax_status = strdup(TEXT_FAX_STATUS_QUEUEING_FAX);
    xsane_fax_project_update_project_status();
    gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), _(xsane.fax_status));
    xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);

    while (pid)
    {
     int status = 0;
     pid_t pid_status = waitpid(pid, &status, WNOHANG);
  
      if ( (pid_status < 0 ) || (pid == pid_status) )
      {
        pid = 0; /* ok, child process has terminated */
      }

      while (gtk_events_pending())
      {
        gtk_main_iteration();
      }
    }

    /* delete created fax files */
    iter_valid = gtk_tree_model_get_iter_first(model, &iter);

    while (iter_valid)
    {
      GValue value_data=G_VALUE_INIT;
      gtk_tree_model_get_value(model, &iter, 1, &value_data);
      char *rem_page = strdup(g_value_get_string(&value_data));
      g_value_unset(&value_data);

      xsane_convert_text_to_filename(&rem_page);

      char fax_filename[PATH_MAX];
      snprintf(fax_filename, sizeof(fax_filename), "%s/%s-fax%s", preferences.fax_project, rem_page, fax_type);
      free(rem_page);

      DBG(DBG_info, "removing %s\n", fax_filename);
      remove(fax_filename);

      iter_valid = gtk_tree_model_iter_next(model, &iter);
    }

    xsane.fax_status = strdup(TEXT_FAX_STATUS_FAX_QUEUED);
    xsane_fax_project_update_project_status();
    gtk_progress_set_format_string(GTK_PROGRESS(xsane.project_progress_bar), _(xsane.fax_status));
    xsane_progress_bar_set_fraction(GTK_PROGRESS_BAR(xsane.project_progress_bar), 0.0);

    xsane_set_sensitivity(TRUE);

    /* gtk_widget_set_sensitive(xsane.project_dialog, TRUE); */
  }

  DBG(DBG_info, "xsane_fax_send: done\n");
}

/* ---------------------------------------------------------------------------------------------------------------------- */
