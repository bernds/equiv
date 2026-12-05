#include "util-widgets.h"

#include <QPaintEvent>

void AspectContainer::fix_aspect ()
{
	if (m_child == nullptr)
		return;
	QSize actual = size ();
	QSize csz;
	if (m_restrict) {
		double a2 = (double)actual.width () / actual.height ();
		if (m_aspect > a2)
			csz = QSize (actual.width (), actual.width () / m_aspect);
		else
			csz = QSize (actual.height () * m_aspect, actual.height ());
	} else
		csz = actual;
	m_child->resize (csz);
	m_child->move ((actual.width () - csz.width ()) / 2,
		       (actual.height () - csz.height ()) / 2);
}

void MyImageView::paintEvent (QPaintEvent *e)
{
	Q_UNUSED (e);
	QPainter painter (this);


	/* The main image is always first, and is drawn at its own position; the extra
	   images are painted around it.  */
	for (size_t i = 0; i < m_placed.size (); i++) {
		auto &p = m_placed[i];
		if (p.img.isNull ()) {
			continue;
		}
		painter.drawImage (p.rect.topLeft (), p.img);
	}
}
