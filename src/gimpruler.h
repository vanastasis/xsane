/* LIBGIMP - The GIMP Library
 * Copyright (C) 1995-1997 Peter Mattis and Spencer Kimball
 *
 * This library is free software: you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library.  If not, see
 * <https://www.gnu.org/licenses/>.
 */

#ifndef __GIMP_GTK3_RULER_H__
#define __GIMP_GTK3_RULER_H__

G_BEGIN_DECLS

#define GIMP_GTK3_TYPE_RULER            (gimp_gtk3_ruler_get_type ())
#define GIMP_GTK3_RULER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), GIMP_GTK3_TYPE_RULER, GimpGtk3Ruler))
#define GIMP_GTK3_RULER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), GIMP_GTK3_TYPE_RULER, GimpGtk3RulerClass))
#define GIMP_GTK3_IS_RULER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), GIMP_GTK3_TYPE_RULER))
#define GIMP_GTK3_IS_RULER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), GIMP_GTK3_TYPE_RULER))
#define GIMP_GTK3_RULER_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), GIMP_GTK3_TYPE_RULER, GimpGtk3RulerClass))


typedef struct _GimpGtk3Ruler        GimpGtk3Ruler;
typedef struct _GimpGtk3RulerPrivate GimpGtk3RulerPrivate;
typedef struct _GimpGtk3RulerClass   GimpGtk3RulerClass;

struct _GimpGtk3Ruler
{
  GtkWidget         parent_instance;

  GimpGtk3RulerPrivate *priv;
};

struct _GimpGtk3RulerClass
{
  GtkWidgetClass  parent_class;

  /* Padding for future expansion */
  void (*_gimp_reserved1) (void);
  void (*_gimp_reserved2) (void);
  void (*_gimp_reserved3) (void);
  void (*_gimp_reserved4) (void);
  void (*_gimp_reserved5) (void);
  void (*_gimp_reserved6) (void);
  void (*_gimp_reserved7) (void);
  void (*_gimp_reserved8) (void);
};

GType       gimp_gtk3_ruler_get_type            (void) G_GNUC_CONST;

GtkWidget * gimp_gtk3_ruler_new                 (GtkOrientation  orientation);

void        gimp_gtk3_ruler_add_track_widget    (GimpGtk3Ruler      *ruler,
                                            GtkWidget      *widget);
void        gimp_gtk3_ruler_remove_track_widget (GimpGtk3Ruler      *ruler,
                                            GtkWidget      *widget);

void        gimp_gtk3_ruler_set_position        (GimpGtk3Ruler      *ruler,
                                            gdouble         position);
gdouble     gimp_gtk3_ruler_get_position        (GimpGtk3Ruler      *ruler);
void        gimp_gtk3_ruler_set_range           (GimpGtk3Ruler      *ruler,
                                            gdouble         lower,
                                            gdouble         upper,
                                            gdouble         max_size);
void        gimp_gtk3_ruler_get_range           (GimpGtk3Ruler      *ruler,
                                            gdouble        *lower,
                                            gdouble        *upper,
                                            gdouble        *max_size);

void	gimp_gtk3_ruler_set_unit_is_decimal (GimpGtk3Ruler *ruler,
                                 gboolean   unit_is_decimal);


G_END_DECLS

#endif /* __GIMP_GTK3_RULER_H__ */
