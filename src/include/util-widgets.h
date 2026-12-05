#ifndef SIZEGRAPHICSVIEW_H
#define SIZEGRAPHICSVIEW_H

/* A collection of a few useful graphics classes, slightly extending their Qt
   base classes.  */

#include <functional>
#include <vector>

#include <QListView>
#include <QRect>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSceneContextMenuEvent>

/* One image placed at a given position within the view.  */

struct placed_image
{
	QImage img;
	QRect rect;
};

/* Two placements match only when the pixels and the geometry both do: a tweak or a rotation can
   leave an image's size untouched while its content differs.  QImage compares pixel data, not
   just dimensions.  */
inline bool operator== (const placed_image &a, const placed_image &b)
{
	return a.img == b.img && a.rect == b.rect;
}

/* A widget which paints any number of placed images.  Single-image viewing is just the
   degenerate case of one placed image at (0, 0); multi-image viewing adds more rects
   beside it.  Doing this inside one widget rather than using child widgets keeps the
   scroll area's widget a single thing to size, and avoids a widget per image.  */

class MyImageView : public QWidget
{
	Q_OBJECT

private:
	std::vector<placed_image> m_placed;

protected:
	void paintEvent (QPaintEvent *e) override;

public:
	MyImageView () : QWidget()
	{
	}
	MyImageView (QWidget *parent) : QWidget (parent)
	{
	}
	void set_image (QImage img)
	{
		set_images ({ placed_image { img, QRect (0, 0, img.width (), img.height ()) } });
	}
	void set_images (const std::vector<placed_image> &v)
	{
		if (v == m_placed)
			return;
		m_placed = v;
		update ();
	}
	void clear () { set_images ({}); }

	/* Replace the image in the first placed slot.  Used for animation frame updates.  */
	void replace_first (const QImage &img)
	{
		if (m_placed.empty ())
			return;
		if (m_placed[0].img == img)
			return;
		m_placed[0].img = img;
		update ();
	}

	const std::vector<placed_image> &images () const { return m_placed; }
};

class SizeScrollArea : public QScrollArea
{
	Q_OBJECT

public:
	SizeScrollArea (QWidget *w) : QScrollArea (w)
	{
	}
signals:
	void resized ();
	void mouse_event (QMouseEvent *);
	void wheel_event (QWheelEvent *);

protected:
	void mousePressEvent (QMouseEvent *e) override
	{
		emit mouse_event (e);
	}
	void mouseMoveEvent (QMouseEvent *e) override
	{
		emit mouse_event (e);
	}
	void mouseDoubleClickEvent (QMouseEvent *e) override
	{
		emit mouse_event (e);
	}
	void mouseReleaseEvent (QMouseEvent *e) override
	{
		emit mouse_event (e);
	}
	void wheelEvent (QWheelEvent *e) override
	{
		emit wheel_event (e);
	}

protected:
	void resizeEvent (QResizeEvent *e) override
	{
		emit resized ();
		QScrollArea::resizeEvent (e);
	}
};

class ClickablePixmap : public QGraphicsPixmapItem
{
	std::function<void (QGraphicsSceneMouseEvent *)> m_callback;
	std::function<bool (QGraphicsSceneContextMenuEvent *e)> m_menu_callback;
public:
	ClickablePixmap (const QPixmap &pm, std::function<void (QGraphicsSceneMouseEvent *)> f,
			 std::function<bool (QGraphicsSceneContextMenuEvent *e)> m)
		: QGraphicsPixmapItem (pm), m_callback (std::move (f)), m_menu_callback (std::move (m))
	{
		/* Supposedly faster.  */
		setShapeMode (QGraphicsPixmapItem::BoundingRectShape);
	}

protected:
	void mousePressEvent (QGraphicsSceneMouseEvent *e) override
	{
		if (e->button () == Qt::LeftButton)
			m_callback (e);

		QGraphicsPixmapItem::mousePressEvent (e);
	}
	void contextMenuEvent (QGraphicsSceneContextMenuEvent *e) override
	{
		if (!m_menu_callback (e))
			QGraphicsPixmapItem::contextMenuEvent (e);
	}
};

class AspectContainer: public QWidget
{
	Q_OBJECT
	double m_aspect = 1;
	bool m_restrict = true;
	QWidget *m_child {};

	void fix_aspect ();
protected:
	void resizeEvent (QResizeEvent *e) override
	{
		fix_aspect ();
		QWidget::resizeEvent (e);
	}
public:
	using QWidget::QWidget;
	void set_aspect (double v, bool restrict = true)
	{
		m_restrict = restrict;
		m_aspect = v == 0 ? 1 : v;
		fix_aspect ();
	}
	void set_child (QWidget *c) { m_child = c; fix_aspect (); }
	void set_restrict (bool r) { m_restrict = r; fix_aspect (); }
};


class ClickableListView: public QListView
{
	Q_OBJECT

signals:
	void doubleclicked ();
	void current_changed ();

protected:
	virtual void mouseDoubleClickEvent (QMouseEvent *) override
	{
		emit doubleclicked ();
	}
	virtual void currentChanged(const QModelIndex &current, const QModelIndex &previous) override
	{
		QListView::currentChanged (current, previous);
		emit current_changed ();
	}
public:
	ClickableListView (QWidget *parent) : QListView (parent)
	{
	}
};

#endif
