#include "util-widgets.h"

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
	QPainter painter (this);
	
	if (!m_img.isNull())
	{
//		printf("%dx%d vs %dx%d\n", m_img.size().width(), m_img.size().height(),
//		       size().width(), size().height());
#if 0
		QRectF target = QRectF (QPoint (0, 0), size());
		QRectF source = QRectF (QPoint (0, 0), m_img.size());
		painter.drawImage (target, m_img, source);
#else
		QPoint p (0, 0);
		painter.drawImage (p, m_img);
#endif
	}
}
