#include <cstdint>
#include <cassert>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <algorithm>

#include <time.h>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QColorDialog>
#include <QProgressDialog>
#include <QVector>
#include <QFileDialog>
#include <QSettings>
#include <QThread>
#include <QCommandLineParser>
#include <QStandardPaths>
#include <QMessageBox>
#include <QApplication>
#include <QTimer>
#include <QMouseEvent>
#include <QDataStream>
#include <QRunnable>
#include <QThreadPool>
#include <QElapsedTimer>
#include <QMovie>
#include <QCryptographicHash>
#include <QDebug>
#include <QRegularExpression>
#include <QScrollBar>
#include <QImageReader>
#include <QWindow>
#include <QRandomGenerator>

#include "equiv.h"
#include "colors.h"
#include "imgentry.h"
#include "util-widgets.h"

#include "prefsdlg.h"
#include "renamedlg.h"

#include "mainwindow.h"
#include "ui_mainwindow.h"

img::~img ()
{
}

QString img_tweaks::to_string () const
{
	QString str;
	if (blacklevel != 0)
		str += "bk:" + QString::number (blacklevel) + ";";
	if (gamma != 0)
		str += "g:" + QString::number (gamma) + ";";
	if (white != Qt::white)
		str += "wb:" + QString::number (white.red ()) + "," + QString::number (white.green ())+ "," + QString::number (white.blue ()) + ";";
	if (sat != 0)
		str += "s:" + QString::number (sat) + ";";
	if (brightness != 0)
		str += "br:" + QString::number (brightness) + ";";
	if (rot != 0)
		str += "rot:" + QString::number (rot) + ";";
	if (mirrored != 0)
		str += "mir;";
	if (cspace_idx != 0)
		str += "cs:" + QString::number (cspace_idx) + ";";
	str += unknown_tags;
	return str;
}

// Return true for obsolete forms that we should rewrite.
bool img_tweaks::from_string (QString s)
{
	static QRegularExpression re1 ("(\\d+),(-?\\d+),(\\d+),(\\d+),(\\d+),(-?\\d+),(-?\\d+)");
	static QRegularExpression re2 ("(\\d+),(-?\\d+),(\\d+),(\\d+),(\\d+),(-?\\d+)");
	static QRegularExpression re3 ("(\\d+),(-?\\d+),(\\d+),(\\d+),(\\d+)");

	auto result1 = re1.match (s);
	if (result1.hasMatch ()) {
		blacklevel = result1.captured (1).toInt ();
		gamma = result1.captured (2).toInt ();
		white.setRed (result1.captured (3).toInt ());
		white.setGreen (result1.captured (4).toInt ());
		white.setBlue (result1.captured (5).toInt ());
		sat = result1.captured (6).toInt ();
		brightness = result1.captured (7).toInt ();
		unknown_tags = QString ();
		return true;
	}
	auto result2 = re2.match (s);
	if (result2.hasMatch ()) {
		blacklevel = result2.captured (1).toInt ();
		gamma = result2.captured (2).toInt ();
		white.setRed (result2.captured (3).toInt ());
		white.setGreen (result2.captured (4).toInt ());
		white.setBlue (result2.captured (5).toInt ());
		sat = result2.captured (6).toInt ();
		unknown_tags = QString ();
		return true;
	}
	auto result3 = re3.match (s);
	if (result3.hasMatch ()) {
		blacklevel = result3.captured (1).toInt ();
		gamma = result3.captured (2).toInt ();
		white.setRed (result3.captured (3).toInt ());
		white.setGreen (result3.captured (4).toInt ());
		white.setBlue (result3.captured (5).toInt ());
		sat = 0;
		unknown_tags = QString ();
		return true;
	}

	static QRegularExpression re_b ("bk:(\\d+);");
	static QRegularExpression re_wb ("wb:(\\d+),(\\d+),(\\d+);");
	static QRegularExpression re_sat ("s:(-?\\d+);");
	static QRegularExpression re_gamma ("g:(-?\\d+);");
	static QRegularExpression re_brite ("br:(-?\\d+);");
	static QRegularExpression re_rot ("rot:(\\d+);");
	static QRegularExpression re_mir ("mir;");
	static QRegularExpression re_cs ("cs:(\\d+);");
	auto result_b = re_b.match (s);
	auto result_wb = re_wb.match (s);
	auto result_sat = re_sat.match (s);
	auto result_gamma = re_gamma.match (s);
	auto result_brite = re_brite.match (s);
	auto result_rot = re_rot.match (s);
	auto result_mir = re_mir.match (s);
	auto result_cs = re_cs.match (s);
	if (result_b.hasMatch ())
		blacklevel = result_b.captured (1).toInt ();
	if (result_sat.hasMatch ()
	    /* Using a single letter "s:" was a poor choice, and then using "cs:" was also a
	       poor choice.  */
	    && !result_cs.hasMatch () || result_sat.capturedStart (1) != result_cs.capturedStart (1))
	{
		sat = result_sat.captured (1).toInt ();
	}
	if (result_gamma.hasMatch ())
		gamma = result_gamma.captured (1).toInt ();
	if (result_brite.hasMatch ())
		brightness = result_brite.captured (1).toInt ();
	if (result_rot.hasMatch ())
		rot = result_rot.captured (1).toInt ();
	mirrored = result_mir.hasMatch ();
	if (result_wb.hasMatch ()) {
		white.setRed (result_wb.captured (1).toInt ());
		white.setGreen (result_wb.captured (2).toInt ());
		white.setBlue (result_wb.captured (3).toInt ());
	}
	if (result_cs.hasMatch ())
		cspace_idx = result_cs.captured (1).toInt ();
	if (result_cs.hasMatch () && result_sat.hasMatch ()
	    && result_sat.capturedStart (1) != result_cs.capturedStart (1) && sat == cspace_idx) {
		printf ("oops\n");
	}
	s.replace (re_b, "");
	s.replace (re_wb, "");
	s.replace (re_sat, "");
	s.replace (re_gamma, "");
	s.replace (re_brite, "");
	s.replace (re_rot, "");
	s.replace (re_mir, "");
	s.replace (re_cs, "");
	unknown_tags = s;
#if 0
	if (!s.isEmpty ())
		qDebug () << "unknown tags: " << s;
#endif
	return false;
}

void MainWindow::start_threads ()
{
	m_render_thread = new QThread;
	m_render_thread->start ();
	m_renderer = new Renderer;
	m_renderer->moveToThread (m_render_thread);
	connect (m_render_thread, &QThread::finished, m_renderer, &QObject::deleteLater);
	connect (m_renderer, &Renderer::signal_render_complete, this, &MainWindow::slot_render_complete);
	connect (this, &MainWindow::signal_render, m_renderer, &Renderer::slot_render);
}

// Called only when the render thread is idle.
void MainWindow::prune_lru (int leave)
{
	dir_entry **pnext = &m_lru;
	int count = 0;
	while (*pnext && count < leave) {
		count++;
		pnext = &(*pnext)->lru_next;
	}
	while (*pnext) {
		dir_entry *e = *pnext;
		int idx = (int)(e - &m_model.vec[0]);
		e->lru_remove ();
		/* Callers should maintain "shown means unlinked", so this shouldn't
		   happend, but it is conservative.  */
		if (is_shown (idx))
			continue;
		/* Discard images.  */
		e->images = nullptr;
	}
	/* Drop queued requests for images not on screen and not wanted for
	   prefetch.  */
	m_queue.erase (std::remove_if (m_queue.begin (), m_queue.end (),
				       [this] (auto &elt) -> bool
				       {
					       return !is_shown (elt.idx) && elt.idx != m_idx - 1 && elt.idx != m_idx + 1;
				       }),
		       m_queue.end ());
}

void MainWindow::image_wheel_event (QWheelEvent *e)
{
	if (e->angleDelta().y() == 0)
		return;

	bool_changer bc (m_inhibit_updates, true);
	ui->scaleComboBox->setCurrentIndex (0);
	if (e->angleDelta().y() < 0)
		m_free_scale /= 1.1;
	else
		m_free_scale *= 1.1;
	scale_changed (0);
}

void MainWindow::pick_wb (QMouseEvent *e)
{
	/* paintEvent draws the main image at its own rect -- centred against the viewport in an
	   unscaled layout when it is shorter than one -- so a view-space click has to be moved back
	   into that space, or it samples pixels below what was clicked.  Anything missing the image
	   picks nothing rather than whatever pixel the uncorrected coordinates would hit. */
	const auto &placed = ui->imageView->images ();
	if (placed.empty ())
		return;
	QRect rect = placed[0].rect;

	QPointF pos = ui->imageView->mapFrom (ui->scrollArea, e->pos ());
	if (!rect.contains (pos.toPoint ()))
		return;
	pos -= QPointF (rect.topLeft ());
	pos *= devicePixelRatio();
	int px = pos.x ();
	int py = pos.y ();

	QSize sz = m_qimg.size ();
	if (px >= 0 && px < sz.width () && py >= 0 && py < sz.height ()) {
		auto &entry = m_model.vec[m_idx];
		QImage img = entry.images->on_disk.toImage ();
		QRgb v = img.pixel (px * m_img_scale, py * m_img_scale);
		v &= 0xFFFFFF;
		QColor clinear1 = srgb_to_linear (QColor (v));
		int cmax = std::max ({ clinear1.red (), clinear1.green (), clinear1.blue () });
		double factor = 255.0 / cmax;
		QColor clinear = QColor (clinear1.red () * factor, clinear1.green () * factor, clinear1.blue () * factor);
		entry.tweaks.white = clinear;
		update_wbcol_button (entry.tweaks.white);
		update_adjustments ();
	}
}

/* Which slot covers pos, which do_layout () put there in the image view's own coordinates.
   The main image is deliberately not a hit: it is already what a double click should promote.  */
int MainWindow::slot_at (const QPoint &pos) const
{
	if (!m_multi_view)
		return -1;
	for (int k = 0; k < MAX_EXTRA; k++) {
		if (placed_extra (k) && m_extra_rect[k].contains (pos))
			return m_extra_idx[k];
	}
	return -1;
}

void MainWindow::image_mouse_event (QMouseEvent *e)
{
	if (m_qimg.isNull ())
		return;

	if (ui->wbPickButton->isChecked ())
		return pick_wb (e);

	/* Double clicking a page beside the main one promotes it and ends any running show.  */
	if (e->type () == QEvent::MouseButtonDblClick) {
		QPoint pos = ui->imageView->mapFrom (ui->scrollArea, e->pos ());
		int idx = slot_at (pos);
		if (idx != -1) {
			stop (true);
			switch_to (idx);
		}
		return;
	}

	if (e->type () == QEvent::MouseButtonRelease) {
		m_mouse_moving = false;
		return;
	}
	QPointF pos = e->position();
//	pos *= devicePixelRatio();
	if (e->type () == QEvent::MouseMove && m_mouse_moving) {
		int xoff = pos.x () - m_mouse_xbase;
		int yoff = pos.y () - m_mouse_ybase;
		m_mouse_xbase = pos.x ();
		m_mouse_ybase = pos.y ();
		QScrollBar *hsb = ui->scrollArea->horizontalScrollBar ();
		QScrollBar *vsb = ui->scrollArea->verticalScrollBar ();
		hsb->setValue (hsb->value () - xoff);
		vsb->setValue (vsb->value () - yoff);
		return;
	}
	if (e->type () != QEvent::MouseButtonPress)
		return;

	m_mouse_moving = true;
	m_mouse_xbase = pos.x ();
	m_mouse_ybase = pos.y ();
}

void MainWindow::slot_save_as (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	img *img = entry.images.get ();
	Renderer *r = m_renderer;
	r->mutex.lock ();
	/* See if the renderer has completed a usable image.  */
	QPixmap to_save = img->corrected;
	r->mutex.unlock ();
	if (to_save.isNull ())
		return;

	QFileDialog dlg (this, tr ("Save image file"), "PNG (*.png)");
	dlg.setAcceptMode (QFileDialog::AcceptSave);
	dlg.setDefaultSuffix (".png");
	if (!dlg.exec ()) {
		return;
	}

	QStringList flist = dlg.selectedFiles ();
	if (flist.isEmpty ())
		return;

	QString filename = flist[0];

	if (!to_save.save (filename, "png"))
		QMessageBox::warning (this, PACKAGE, tr ("Failed to save image!"));
}

void MainWindow::help_about ()
{
	QString txt = "<p>" PACKAGE "</p>";
	txt = tr ("<p>Copyright \u00a9 2022\nBernd Schmidt &lt;bernds_cb1@t-online.de&gt;</p>");
	txt += tr ("<p>This is a simple image viewer that allows for some simple nondestructive editing.</p>"
		   "<p>Space and 'b' go forward and backward in the list of images.</p>"
		   "<p>Use 'f' and 't' to show or hide the files and tools panes.</p>"
		   "<p>Use 'z' to toggle scaling.</p>"
		   "<p>Press 'F5' to start a randomized slideshow.</p>"
		   "<o>Using Ctrl-'c' and Ctrl-'v', or the "
		   "corresponding buttons in the tools pane, you can copy and paste edit settings such as "
		   "white balance.</p><p>See the README for more information.</p>");

	QMessageBox mb (this);
	mb.setWindowTitle (PACKAGE);
	mb.setTextFormat (Qt::RichText);
	mb.setText (txt);
	mb.exec ();
}

/* Prepare for a change of the item model by flushing the render thread and
   increasing the generation number.  */
void MainWindow::update_model_gen ()
{
	/* First, wait for the render thread to complete its current job.  We then flush
	   the queue so that any call to slot_render_complete just exits.  */
	m_renderer->completion_sem.acquire ();
	m_renderer->completion_sem.release ();
	m_model_gen++;
}

void MainWindow::discard_entries ()
{
	update_model_gen ();

	bool_changer bc (m_inhibit_updates, true);

	m_idx = -1;
	stop_animation ();
	enable_file_actions (false);
	m_qimg = QImage();
	ui->imageView->set_image(QImage());
	m_slide_timer.stop ();
	m_resize_timer.stop ();
	m_sliding = false;
	m_lru = nullptr;
	/* The model is about to be replaced, so slot contents no longer index into it.  */
	m_extra_idx.fill (-1);
	m_extra_img.fill (QImage ());
	m_extra_rect.fill (QRect ());
	m_queue.clear ();
	m_model.reset ();
}

int MainWindow::scan_cwd (QString prev_entry_name)
{
	int new_idx = -1;
	auto dirlist = m_cwd.entryInfoList (QDir::Dirs | QDir::NoDot, QDir::Name);
	auto filelist = m_cwd.entryInfoList (QDir::Files, QDir::Name);
	for (auto &dn: dirlist)
		m_model.vec.emplace_back (m_cwd, dn.fileName (), true);
	m_first_file_idx = m_model.vec.size ();
	for (auto &fn: filelist) {
		QString s = fn.fileName ();
		m_model.vec.emplace_back (m_cwd, s, false);
		if (!prev_entry_name.isEmpty () && s == prev_entry_name)
			new_idx = m_model.vec.size () - 1;
	}
	return new_idx;
}

/* Used in only one place: to scan arguments given on the command line.  */
void MainWindow::scan (const QString &filename)
{
	bool opened = false;
	if (!filename.isEmpty ()) {
		QFileInfo f (filename);

		if (f.exists () && !f.isDir ()) {
			opened = true;
			m_cwd = f.dir ();
			m_model.vec.emplace_back (f.dir (), f.fileName (), false);
			m_first_file_idx = 0;
		}
	}
	if (!opened) {
		m_cwd = QDir (filename);
		if (!m_cwd.exists ()) {
			fprintf (stderr, "unknown file or directory\n");
			exit (1);
		}
		scan_cwd ();
	}
}

#if 0
/* Abandoned for the moment - Import image settings for the current directory, by analogy with picasa.ini.  */
void MainWindow::import_settings ()
{
	QString path = m_cwd.absoluteFilePath (DB_FILENAME);
	if (!QFile::exists (path))
		return;
	m_img_settings = std::make_unique<QSettings> (path, QSettings::IniFormat);
	for (auto &e: m_model.vec) {
		if (e.isdir)
			continue;
		if (m_img_settings->contains (e.name))
		{
		}
	}
}
#endif

/* Take an image from the queue and signal the render thread.
   This must ensure that if the current image is queued, it is picked first.  */

void MainWindow::restart_render ()
{
	// Reentering this function is always a mistake, so ensure that it doesn't happen.
	static bool reentry_guard = false;
	if (reentry_guard)
		abort ();
	bool_changer bc (reentry_guard, true);

	Renderer *r = m_renderer;

	/* Move the current image to the back.  */
	auto it = m_queue.begin ();
	auto end = m_queue.end ();
	while (it != end) {
		if (it->idx == m_idx) {
			std::rotate (it, it + 1, end);
			assert (m_queue.back ().idx == m_idx);
			break;
		}
		it++;
	}

	for (;;) {
		if (m_render_queued || m_queue.empty ())
			return;

		imgq q = m_queue.back ();
		m_queue.pop_back ();
		auto &entry = m_model.vec[q.idx];
		if (q.load) {
			// printf ("Loading %d\n", q.idx);
			load (q.idx, false);
		}
		img *img = entry.images.get ();
		if (img == nullptr || img->on_disk.isNull ())
			continue;
		if (q.changed) {
			img->corrected = QPixmap ();
			img->scaled = QPixmap ();
		}
		if (r->completion_sem.available () == 0)
			abort ();
		// printf ("queue render %d, wait (%d)\n", q.idx, r->completion_sem.available ());
		r->completion_sem.acquire ();
		// printf ("queue render %d\n", q.idx);
		m_render_queued = true;
		bool tweaked = ui->tweaksGroupBox->isChecked ();
		img_tweaks *tw = tweaked ? &entry.tweaks : &m_no_tweaks;
		QSize sz = size_for_image (entry, false, q.avail);
		emit signal_render (q.idx, m_model_gen, entry.images.get (), tw, sz.width (), sz.height (),
				    tweaked);
		break;
	}
}

void MainWindow::slot_render_complete (int idx, int gen)
{
	if (gen != m_model_gen)
		return;

//	printf ("render complete: %d\n", idx);
	m_render_queued = false;
	prune_lru ();
	if (idx == m_idx)
		rescale_current ();
	/* An extra image may also have just arrived; bring it in if so.  */
	for (int k = 0; k < MAX_EXTRA; k++)
		if (m_extra_idx[k] == idx) {
			rescale_extra (k);
			do_layout ();
		}
	restart_render ();
}

void MainWindow::enqueue_render (int idx, bool changed, bool load, const QSize &avail)
{
	for (auto &q: m_queue)
		if (q.idx == idx) {
			q.changed |= changed;
			q.load |= load;
			q.avail = avail;
			return;
		}
	m_queue.emplace_back (idx, changed, load, avail);
	restart_render ();
}

void MainWindow::load_adjustments (dir_entry &e)
{
	QSqlQuery q (m_db);
	QString qstr = QString ("select tweaks from img_tweaks where md5=\'%1\'").arg (e.hash);
	// qDebug () << qstr;
	if (q.exec (qstr) && q.next ()) {
		// qDebug () << "good " << q.value (0);
		if (e.tweaks.from_string (q.value (0).toString ()))
			send_tweaks_to_db (e);
	}
}

QString MainWindow::load (int idx, bool do_queue)
{
	auto &entry = m_model.vec[idx];
	if (!entry.images)
		entry.images = std::make_unique<img> ();
	QString path = entry.path ();
	QFileInfo info (path);
	if (entry.images->on_disk.isNull () || entry.images->mtime != info.lastModified ())
	{
		if (!entry.images->on_disk.isNull ()) {
			/* Files were modified.  Flush the render thread, then remove old images.  */
			m_renderer->completion_sem.acquire ();
			m_renderer->completion_sem.release ();
			entry.images->linear = QImage ();
			entry.images->corrected = QPixmap ();
			entry.images->scaled = QPixmap ();
			/* We'll load new adjustments, if any, later.  */
			entry.tweaks = m_no_tweaks;
		}
		QImageReader reader(path);
		reader.setAutoTransform (true);
		QImage img = reader.read();
		if (img.isNull()) {
			entry.hash = QString ();
			return QString ();
		}
		int w = img.width ();
		int h = img.height ();
		if (w > 2 && h > 2) {
			uint64_t ravg = 0;
			uint64_t gavg = 0;
			uint64_t bavg = 0;
			for (int x = 1; x < w - 1; x++) {
				QColor c1 = img.pixel (x, 0);
				QColor c2 = img.pixel (x, h - 1);
				ravg += c1.red () + c2.red ();
				gavg += c1.green () + c2.green ();
				bavg += c1.blue () + c2.blue ();
			}
			entry.images->border_avgh = ravg * l_factor_r + gavg * l_factor_g + bavg * l_factor_b;
			entry.images->border_avgh /= 2 * (w - 2);
			entry.images->border_avgh /= 255;
			ravg = gavg = bavg = 0;
			for (int y = 0; y < h; y++) {
				QColor c1 = img.pixel (0, y);
				QColor c2 = img.pixel (w - 1, y);
				ravg += c1.red () + c2.red ();
				gavg += c1.green () + c2.green ();
				bavg += c1.blue () + c2.blue ();
			}
			entry.images->border_avgv = ravg * l_factor_r + gavg * l_factor_g + bavg * l_factor_b;
			entry.images->border_avgv /= 2 * h;
			entry.images->border_avgv /= 255;
		}
		QFile f (path);
		if (!f.open (QIODevice::ReadOnly))
		{
			entry.hash = QString();
			return QString();
		}
		// MD5 is apparently quite bad, but it is supposed to be used to
		// identify thumbnail files. If we ever want to support thumbnails,
		// it makes little sense to compute two different hashes for the same file.
		// So, stick with MD5. It's not like correct white balance is likely to
		// be security relevant.
		QCryptographicHash hash (QCryptographicHash::Md5);
		hash.addData (&f);
		f.close ();
		entry.hash = hash.result ().toBase64 (QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
		entry.images->mtime = info.lastModified ();
		entry.images->on_disk = QPixmap::fromImage (img);
		load_adjustments (entry);
		if (do_queue)
			enqueue_render (idx, false, false, viewport_size ());
	}
	m_cur_img_size = info.size ();
	return entry.name;
}

void MainWindow::update_background ()
{
	if (m_idx == -1)
		return;
	auto &entry = m_model.vec[m_idx];
	img *img = entry.images.get ();
	if (img == nullptr || img->on_disk.isNull ())
		return;
	QSize viewsz = ui->scrollArea->viewport ()->size ();
	QSize imgsz = img->on_disk.size ();
	// vx / vy > ix / iy: image is taller, use side entries.
	double v = imgsz.height () * viewsz.width () > imgsz.width () * viewsz.height () ? img->border_avgv : img->border_avgh;
	QSettings settings;
	int style = 0;
	if (settings.contains ("mainwin/background"))
		style = settings.value ("mainwin/background").toInt ();
	char chex[10] = "";
	if (style == 5) {
		sprintf (chex, "#%02x%02x%02x", (int)(255 * v), (int)(255 * v), (int)(255 * v));
	}

	// You'd think this should be using linear RGB somehow, but this seems to work better
	// than anything else I tried.
	QColor c (style == 5 ? QColor (chex)
		  : style == 0 ? QColor (Qt::black)
		  : style == 1 ? QColor ("#404040")
		  : style == 2 ? QColor ("#808080")
		  : style == 3 ? QColor ("#c0c0c0")
		  : QColor (Qt::white));
	ui->scrollArea->viewport()->setStyleSheet ("background-color: " + c.name());
}

QSize MainWindow::viewport_size () const
{
	return ui->scrollArea->viewport ()->size ();
}

/* Natural pixel size of an entry's source image, rotation applied, without requiring that
   it has already been decoded.  Images are loaded lazily, so an entry picked as an extra
   has no img yet; asking the file for its header dimensions is enough to lay it out, and
   the render thread fills in the pixels afterwards.  Null when there is no readable image
   at all.  */

static QSize source_size (const dir_entry &e)
{
	QSize sz;
	img *im = e.images.get ();
	if (im != nullptr && !im->on_disk.isNull ())
		sz = im->on_disk.size ();
	else {
		QImageReader r (e.path ());
		sz = r.size ();
	}
	if (sz.isEmpty ())
		return QSize ();
	if (e.tweaks.rot == 90 || e.tweaks.rot == 270)
		sz.transpose ();
	return sz;
}

/* The pure part of size_for_image (): the device-pixel size 'entry' is rendered at, given
   the display settings as arguments and 'avail', the box it may fill in logical pixels.
   No side effects on purpose: place_extras () asks the same question to decide whether a
   cached pixmap is already exactly what this pass would request.  */
static QSize image_render_size (const dir_entry &entry, int scale_idx, double free_scale,
				const QSize &avail, double dpr)
{
	/* Not img->on_disk.size () here: this is called for entries that have not been decoded
	   yet, and entry.images is null for those.  */
	QSize img_sz = source_size (entry);
	if (img_sz.isEmpty ())
		return QSize ();

	QSize wanted_sz = img_sz;

	if (scale_idx == 0) {
		wanted_sz *= free_scale;
	} else {
		/* Nothing to fit into: the viewport has not been sized yet, or a caller passed a rect that
		   was never laid out.  Every caller treats an empty answer as "keep what I have", so saying
		   so here beats scaling to a negative size and yielding a null pixmap with nothing drawn.
		   avail always says exactly what it means; callers that want the viewport pass
		   viewport_size ().  */
		if (avail.width () <= 0 || avail.height () <= 0) {
			return QSize ();
		}
		QSize sz = avail * dpr;
		QSize scale_sz = sz;
		if (scale_idx == 1)
			scale_sz.setHeight (INT_MAX);
		wanted_sz.scale (scale_sz, Qt::KeepAspectRatio);
	}

	return wanted_sz;
}

/* Compute the device-pixel size 'entry' should be drawn at.
   'avail' is the space we are allowed to fit into, in logical pixels (it is multiplied by
   the device pixel ratio below, exactly as the viewport size is).  */
QSize MainWindow::size_for_image (const dir_entry &entry, bool shown, const QSize &avail)
{
	int scale_idx = ui->scaleComboBox->currentIndex ();

	update_background ();

	QSize wanted_sz = image_render_size (entry, scale_idx, m_free_scale, avail,
					     devicePixelRatio ());

	if (shown && !wanted_sz.isEmpty ()) {
		if (scale_idx == 0) {
			m_img_scale = 1.0 / m_free_scale;
		} else {
			QSize img_sz = source_size (entry);
			m_img_scale = wanted_sz.width () == 0 ? 1 : (double)img_sz.width () / wanted_sz.width ();
		}
	}

	return wanted_sz;
}

void MainWindow::rescale_current ()
{
	if (m_idx == -1)
		return;

	int scale_idx = ui->scaleComboBox->currentIndex ();
	bool do_scale = scale_idx > 0 || m_free_scale != 1;

	auto &entry = m_model.vec[m_idx];
	img *entry_img = entry.images.get ();
	if (entry_img->on_disk.isNull ())
		return;

	update_background ();

	Renderer *r = m_renderer;
	r->mutex.lock ();
	/* See if the renderer has completed a usable image. This is verified a bit more
	   a little further down.  */
	QPixmap preferred = do_scale ? entry_img->scaled : entry_img->corrected;
	r->mutex.unlock ();

	// line_terminator lt (stdout);

	/* The main image fills the viewport; do_layout () lays it out at (0, 0) at that same
	   size, so there is only ever one figure to keep in step.  */
	QSize wanted_sz = size_for_image (entry, true, viewport_size ());

	/* Give up cleanly rather than scaling to an empty target, which yields a null
	   image and makes do_layout clear the whole view.  */
	if (wanted_sz.isEmpty ()) {
		return;
	}

	bool preferred_good = false;
	if (!preferred.isNull ()) {
		// printf ("found preferred %d x %d", preferred.width (), preferred.height ());
		if (render_settings_match (entry)
		    && (!do_scale || wanted_sz == preferred.size ()))
		{
			preferred_good = true;
			// printf ("good picture, no work needed ");
		}
		if (!preferred_good) {
			// printf ("enqueue again ");
			enqueue_render (m_idx, false, false, viewport_size ());
		}

	}
	QPixmap final_img = preferred;
//	printf("%f %f\n", (double)final_img.devicePixelRatio(), devicePixelRatio());
	final_img.setDevicePixelRatio (devicePixelRatio());
	if (!preferred_good) {
		final_img = entry_img->on_disk;
		if (entry.tweaks.rot != 0 || entry.tweaks.mirrored) {
			QTransform t;
			t.rotate (entry.tweaks.rot);
			if (entry.tweaks.mirrored)
				t.scale(-1, 1);
			final_img = final_img.transformed (t);
		}
		if (do_scale)
			final_img = final_img.scaled (wanted_sz, Qt::KeepAspectRatio, Qt::FastTransformation);
	}
	QImage img = final_img.toImage();
	img.setDevicePixelRatio (devicePixelRatio());
	m_qimg = img;
	/* The animation frame was scaled against the previous m_qimg.  Redo it at the new
	   size before laying out, so do_layout sees a frame matching main_sz.  This covers
	   window resizes, scale-mode changes and the async render completing.  */
	if (m_movie && !m_anim_frame.isNull ())
		slot_movie_frame ();
	/* Positioning, sizing and painting the whole set now happen in one place.  */
	do_layout ();
}

/* ---------------- Animated GIFs ----------------

   One QMovie, owned by MainWindow and bound to m_idx.  It lives on the GUI thread and
   never goes near the render pipeline: a GIF plays in its own colours, with no white
   balance, gamma, saturation or linearisation applied per frame.  Those tweaks exist for
   scanned pages, and the renderer's per-pixel min/max walk cannot run at frame rate
   anyway.  Paused, or animation disabled, a GIF simply shows its first frame - which is
   what img::on_disk holds - so there is no special-case painting anywhere.  */

bool MainWindow::is_animated (const QString &path)
{
	auto it = m_anim_cache.constFind (path);
	if (it != m_anim_cache.constEnd ())
		return *it;

	/* frameCount () parses the header rather than the pixels, and is the only reliable
	   way to tell a still GIF from an animated one - the file suffix is wrong in both
	   directions.  A QMovie that turns out to be static is discarded immediately.  */
	bool anim = false;
	{
		QMovie probe (path);
		anim = probe.isValid () && probe.frameCount () > 1;
	}
	m_anim_cache.insert (path, anim);
	return anim;
}

void MainWindow::start_animation (int idx)
{
	stop_animation ();

	if (idx == -1 || !m_animate_gifs || idx >= (int)m_model.vec.size ())
		return;

	auto &entry = m_model.vec[idx];
	if (entry.isdir)
		return;

	QString path = entry.path ();
	if (!is_animated (path))
		return;

	QMovie *m = new QMovie (path, QByteArray (), this);
	if (!m->isValid () || m->frameCount () <= 1) {
		delete m;
		return;
	}

	/* CacheAll is far cheaper per frame but costs roughly frameCount x w x h x 4 bytes.
	   A 129-frame 412x303 GIF measured ~64 MB fully cached, which is too much to sit
	   alongside the LRU, so estimate up front and fall back to decoding per frame.  */
	/* currentImage () returns a null image until start () has run, so sizing the estimate
	   from it yields 0 and silently selects CacheAll for every GIF - which for a
	   129-frame 412x303 file is the ~64 MB the probe measured.  Take the frame size from
	   the header instead, which is available before anything is decoded. */
	QSize fsz = QImageReader (path).size ();
	if (fsz.isEmpty ())
		fsz = QSize (1, 1);
	double est = (double)m->frameCount () * fsz.width () * fsz.height () * 4;
	m->setCacheMode (est <= 32.0 * 1024 * 1024 ? QMovie::CacheAll : QMovie::CacheNone);

	/* Deliberately not calling setLoops (): the GIF's own loop count is what we want,
	   and QMovie honours it.  (loopCount () reports -1 for infinite in Qt6.)  */
	m_movie = m;
	m_movie_idx = idx;
	m_anim_paused = false;
	connect (m, &QMovie::frameChanged, this, &MainWindow::slot_movie_frame);
	m->start ();
	slot_movie_frame ();
}

void MainWindow::stop_animation ()
{
	if (m_movie) {
		m_movie->stop ();
		delete m_movie;
		m_movie = nullptr;
	}
	m_movie_idx = -1;

	if (!m_anim_frame.isNull ()) {
		m_anim_frame = QImage ();
		/* Put the poster frame back, or the view keeps showing a stale frame.  */
		if (m_idx != -1 && !m_qimg.isNull ())
			ui->imageView->replace_first (m_qimg);
	}
}

void MainWindow::slot_movie_frame ()
{
	if (m_movie == nullptr || m_idx == -1 || m_idx >= (int)m_model.vec.size ())
		return;
	if (m_qimg.isNull ())
		return;

	QImage f = m_movie->currentImage ();
	if (f.isNull ())
		return;

	/* Rotation and mirroring are cheap enough to apply per frame and keep the animation
	   consistent with the poster frame.  The colour tweaks are not - see the note above.  */
	auto &entry = m_model.vec[m_idx];
	if (entry.tweaks.rot != 0 || entry.tweaks.mirrored) {
		QTransform t;
		t.rotate (entry.tweaks.rot);
		if (entry.tweaks.mirrored)
			t.scale (-1, 1);
		f = f.transformed (t);
	}

	/* Frames are not guaranteed to match the canvas size - QMovie exposes frameRect ()
	   precisely because sub-rectangle frames exist.  Scale anything that does not match
	   into the rect the poster frame was laid out in, so the layout never has to move.
	   This is what makes the choice of sizing basis non-critical.  */
	if (f.size () != m_qimg.size ())
		f = f.scaled (m_qimg.size (), Qt::IgnoreAspectRatio, Qt::FastTransformation);
	f.setDevicePixelRatio (devicePixelRatio ());

	m_anim_frame = f;
	ui->imageView->replace_first (f);
}

/* Does the renderer's stamped record for 'entry' match the display settings now in effect?
   The stamps describe what produced entry.images->{corrected,scaled}, so a mismatch means
   cached pixmaps predate a settings change and must not be shown as they are.  Shared by
   rescale_current () and rescale_extra () -- the same question asked at the same moment of
   the same object in both.  */
bool MainWindow::render_settings_match (const dir_entry &entry) const
{
	img *im = entry.images.get ();
	if (im == nullptr)
		return false;
	bool tweaks_ui = ui->tweaksGroupBox->isChecked ();
	return entry.tweaks.rot == im->render_rot
	    && entry.tweaks.mirrored == im->render_mirror
	    && (!tweaks_ui || entry.tweaks.cspace_idx == im->linear_cspace_idx)
	    && tweaks_ui == im->render_tweaks;
}

/* Fetch and scale the image for extra slot 'which' at the size do_layout gave it.  This is
   a reduced copy of rescale_current: the extras do not get the unscaled/free-scale path and
   they never drive the size label or the LRU, so there is much less to do.  */

void MainWindow::rescale_extra (int which)
{
	if (m_extra_idx[which] == -1) {
		m_extra_img[which] = QImage ();
		return;
	}

	auto &entry = m_model.vec[m_extra_idx[which]];
	img *entry_img = entry.images.get ();
	if (entry_img == nullptr || entry_img->on_disk.isNull ()) {
		m_extra_img[which] = QImage ();
		return;
	}

	/* No test for "has this slot been laid out" here on purpose.  A slot choose_extras ()
	   claimed but do_layout () never reached has an empty rect, and size_for_image () now
	   answers a rect it cannot use with an empty QSize -- one place to reason about instead
	   of a second check that had to know what a cleared QRect holds.  */
	QSize avail = m_extra_rect[which].size ();
	QSize wanted = size_for_image (entry, true, avail);
	if (wanted.isEmpty ()) {
		m_extra_img[which] = QImage ();
		return;
	}

	Renderer *r = m_renderer;
	QPixmap preferred;
	{
		QMutexLocker l (&r->mutex);
		preferred = entry_img->scaled;
	}

	QPixmap final_img;
	if (!preferred.isNull () && preferred.size () == wanted
	    && render_settings_match (entry)) {
		final_img = preferred;
	} else {
		final_img = entry_img->on_disk;
		if (entry.tweaks.rot != 0 || entry.tweaks.mirrored) {
			QTransform t;
			t.rotate (entry.tweaks.rot);
			if (entry.tweaks.mirrored)
				t.scale (-1, 1);
			final_img = final_img.transformed (t);
		}
		final_img = final_img.scaled (wanted, Qt::KeepAspectRatio, Qt::FastTransformation);
	}

	QImage im = final_img.toImage ();
	im.setDevicePixelRatio (devicePixelRatio ());
	m_extra_img[which] = im;
}

/* =============================================================================
 * The next section is code to choose which images are shown beside the main one.
 */

bool MainWindow::is_file_at (int idx) const
{
	return m_first_file_idx >= 0 && idx >= m_first_file_idx
	   && idx < (int)m_model.vec.size () && !m_model.vec[idx].isdir;
}

/* The next file in browsing order, with the subdirectories skipped and the end of the list
   wrapping round to the first file.  With only one file that is the file itself.

   This replaces translating between an index and a rank among the files: walking forward one
   image or taking the run of images after it are both just repeated steps here, so there is no
   modulo to get wrong at either end of a directory.  */
int MainWindow::next_file_after (int idx) const
{
	int n = (int)m_model.vec.size ();
	/* At least one step lands on a file -- idx itself is one, and the wrap can only reach the
   first -- so this cannot spin forever even when directories run to the end of the list.  */
	idx = idx + 1 >= n ? m_first_file_idx : idx + 1;
	while (m_model.vec[idx].isdir)
		idx = idx + 1 >= n ? m_first_file_idx : idx + 1;
	return idx;
}

/* Is this image already on screen, either as the main one or in a slot?  A random pick
   must never return one of these: an image shown twice would leave a hole, because a
   layout that finds its batch repeating m_idx drops the slot.  */
bool MainWindow::placed_extra (int k) const
{
	return m_extra_idx[k] != -1 && !m_extra_rect[k].isEmpty ();
}

bool MainWindow::is_shown (int idx) const
{
	if (idx == m_idx)
		return true;
	for (int k = 0; k < MAX_EXTRA; k++)
		if (m_extra_idx[k] == idx)
			return true;
	return false;
}

/* A random main image, from the files that are not already on screen.  -1 if there is
   nothing else to show, which a one-file directory is.  */
int MainWindow::pick_random_main () const
{
	std::vector<int> pool;
	pool.reserve (m_model.vec.size ());
	for (size_t i = 0; i < m_model.vec.size (); i++) {
		if (m_model.vec[i].isdir)
			continue;
		int idx = (int)i;
		if (!is_shown (idx))
			pool.push_back (idx);
	}
	if (pool.empty ()) {
		/* A full companion batch can cover every file but the main image; a show that
		   refused to pick from those would stop advancing for good.  Anything already
		   on screen is fair game as the next main -- choose_extras() redraws the batch
		   around it in the same breath. */
		for (size_t i = 0; i < m_model.vec.size (); i++) {
			if (!m_model.vec[i].isdir && (int)i != m_idx)
				pool.push_back ((int)i);
		}
	}
	if (pool.empty ())
		return -1;	/* a single-file directory: nothing else to show */
	return pool[QRandomGenerator::global ()->bounded ((int)pool.size ())];
}

/* Choose the images beside the current one and lay them out.

   How they are chosen follows from the modes chosen by the user through two checkboxes.

   A slot keeps its image when it is picked for again, so a re-pick that happens to choose
   the same batch does not throw away everything on screen; otherwise the cached pixmap is
   dropped here and do_layout () queues a fresh render at whatever rect this pass gives.

   The batches themselves always come from here, but during random sliding do_layout () may
   substitute within one: whether an image is too small depends on how much of the spare area
   is left by the time its slot comes up, and only the layout knows that.  */
void MainWindow::choose_extras ()
{
	int want = m_multi_view ? MAX_EXTRA : 0;
	std::vector<int> picks;

	if (want > 0 && is_file_at (m_idx)) {
		if (!m_rand_extras) {
			/* The run of files after the current one, wrapping at the end.  What is in
			   the slots now is deliberately not treated as taken: this very window overwrites
			   those slots, and honouring them would drop the pages that slide into it --
			   the batch would come out non-contiguous instead of moving along by one.  */
			for (int idx = m_idx; (int)picks.size () < want; ) {
				idx = next_file_after (idx);
				if (idx == m_idx)
					break;	/* the directory holds fewer files than a full batch */
				picks.push_back (idx);
			}
		} else {
			/* Everything in the directory that is not already on screen, then want
			   of them drawn without replacement -- a partial Fisher-Yates.  */
			/* Same reasoning as the sequential branch above: whatever sits in the slots
			   now belongs to the batch being replaced, so only the new main image is
			   out of reach.  Honouring is_shown() here would exclude last slide's
			   companions too and shrink the pool every tick until batches came out
			   nearly empty -- or pick_random_main() below found nothing left to show. */
			std::vector<int> pool;
			for (size_t i = 0; i < m_model.vec.size (); i++) {
				if (!m_model.vec[i].isdir && (int)i != m_idx)
					pool.push_back ((int)i);
			}
			auto &rng = *QRandomGenerator::global ();
			for (int n = 0; n < want && n < (int)pool.size (); n++) {
				int j = n + rng.bounded ((int)pool.size () - n);
				std::swap (pool[n], pool[j]);
				picks.push_back (pool[n]);
			}
		}
	}


	for (int k = 0; k < MAX_EXTRA; k++) {
		int idx = k < (int)picks.size () ? picks[k] : -1;
		if (m_extra_idx[k] != idx) {
			/* A different image, so nothing cached belongs in this slot any more.  */
			m_extra_img[k] = QImage ();
			m_extra_rect[k] = QRect ();
			/* The evicted page has left the screen for good: hand it to the LRU
			   so that memory gets freed.  */
			if (m_extra_idx[k] != -1 && is_file_at (m_extra_idx[k])
			    && m_extra_idx[k] != m_idx)
				add_to_lru (m_model.vec[m_extra_idx[k]]);
		}
		/* A re-picked page may still sit on the LRU list from an earlier eviction.
		   It is being shown again, so it must come off: same reason as above --
		   prune_lru () discards both the decode and any pending render request of
		   linked entries, which would leave this slot blank for good.  Also keeps
		   add_to_lru () from ever linking a second time and corrupting the list. */
		if (idx != -1)
			m_model.vec[idx].lru_remove ();
		m_extra_idx[k] = idx;
	}

	do_layout ();
}

/* Read the options from the settings. Also called after settings were changed directly.  */

void MainWindow::load_config ()
{
	QSettings settings;
	m_multi_view = settings.value ("mainwin/multi_view", false).toBool ();
	m_rand_main = settings.value ("mainwin/rand_main", true).toBool ();
	m_rand_extras = settings.value ("mainwin/rand_extras", true).toBool ();

	/* The toggles live in the Files dock.  Bring them in line with what we just read
	   without firing the handler that writes these keys back.  */
	QSignalBlocker bm (ui->multiViewCheck), b1 (ui->randMainCheck), b2 (ui->randExtrasCheck);
	ui->multiViewCheck->setChecked (m_multi_view);
	ui->randMainCheck->setChecked (m_rand_main);
	ui->randExtrasCheck->setChecked (m_rand_extras);

	update_tweaks_available ();
}

/* The Files-dock controls write straight to QSettings, the way the preferences dialog does,
   so a change takes effect at once and survives a restart.  */

void MainWindow::update_tweaks_available ()
{
	/* This one gets too confusing with multi-image view.  */
	ui->tweaksPanelWidget->setEnabled (!m_multi_view);
	/* Extras appear only in multi-image view.  */
	ui->randExtrasCheck->setEnabled (m_multi_view);
}

void MainWindow::view_controls_toggled ()
{
	QSettings settings;
	settings.setValue ("mainwin/multi_view", ui->multiViewCheck->isChecked ());
	settings.setValue ("mainwin/rand_main", ui->randMainCheck->isChecked ());
	settings.setValue ("mainwin/rand_extras", ui->randExtrasCheck->isChecked ());
	load_config ();
	choose_extras ();
}


/* Decide where every shown image goes and hand the whole set to the view.

   Deal with the main image first to size and place it ideally, then optionally
   fill the remaining space with extra images. This always reduces the remaining
   space by a rectangle (either at the top or the left). Repeat until we run
   out of candidates or one of the minimal size conditions triggers.  */
/* Everything the pass derives from state: order after skip swaps, one rect per slot and the
   pixmap each keeps.  Touches no member layout state -- commit_layout () is where it becomes
   real. */
MainWindow::extra_placement MainWindow::place_extras (QSize vs, double dpr)
{
	extra_placement res {};

	/* Logical size of the main image as it was just rendered.  */
	QSize main_sz = m_qimg.size () / dpr;

	/* Logical size an image occupies at its natural (unscaled) setting.  */
	auto natural_size = [&] (int i) -> QSize {
		QSize sz = source_size (m_model.vec[i]);
		if (sz.isEmpty ())
			return QSize ();
		return QSize (qRound (sz.width () * m_free_scale / dpr),
				      qRound (sz.height () * m_free_scale / dpr));
	};

	/* What the previous pass committed, for the reuse test below. */
	int prev_idx[MAX_EXTRA];
	QImage prev_img[MAX_EXTRA];
	for (int k = 0; k < MAX_EXTRA; k++) {
		prev_idx[k] = m_extra_idx[k];
		prev_img[k] = m_extra_img[k];
	}

	int scale_idx = ui->scaleComboBox->currentIndex ();
	bool natural = scale_idx == 0;

	/* One vertical framing rule for every page of an unscaled batch, main included: centred
	   against the viewport height, anything taller than it pinned to its top edge.  */
	auto frame_top = [&] (int h) { return qMax (0, (vs.height () - h) / 2); };

	/* Scaled modes keep the main image at the origin: their spare area is sized from it
	   sitting there.  */
	res.main_rect = QRect (QPoint (0, natural ? frame_top (main_sz.height ()) : 0), main_sz);

	bool can_skip = m_rand_extras;

	/* Space left beside the main image, used only when scaling.  Unscaled pages go on
	   one row at their own size and are never shrunk to fit.  */
	QRect spare;
	bool spare_inset_x = false;	/* which axis the main image was inset from */
	if (vs.width () - main_sz.width () >= 64) {
		spare = QRect (main_sz.width () + MULTI_GAP, 0,
					   vs.width () - main_sz.width () - MULTI_GAP, vs.height ());
		spare_inset_x = true;
	} else if (!natural && vs.height () - main_sz.height () >= 64) {
		spare = QRect (0, main_sz.height () + MULTI_GAP, vs.width (),
					   vs.height () - main_sz.height () - MULTI_GAP);
	}

	/* The area not yet given away: each page takes a strip from one side and leaves a
	   smaller rectangle behind -- one rectangle, no rows or columns.  */
	QRect region = spare;
	const int gap = MULTI_GAP;
	/* Bookkeeping for the run currently being laid out; re-spaced evenly once it ends.
	   A change of direction starts a new run.  */
	int run_k0 = -1;
	int run_dir = 0;	/* 0 none, 1 down, 2 right */
	int run_o0 = 0;		/* trailing edge of whatever precedes the run */
	int run_s0 = 0;		/* region.size () along the run, plus that leading gap */
	int last_k = -1;
	int last_dir = 0;

	/* Skip replacement: candidates come off the tail, emptied to -1 as they move in.  */
	int tail = -1;
	for (int k = MAX_EXTRA; k-- > 0;)
		if (m_extra_idx[k] != -1) {
			if (tail == -1)
				tail = k;
		} else
			assert (tail == -1);

	/* Skips reorder slots locally; the owners only become member state at commit. */
	int work[MAX_EXTRA];
	for (int k = 0; k < MAX_EXTRA; k++)
		work[k] = m_extra_idx[k];

	for (int k = 0; k < MAX_EXTRA;) {
		if (!region.isValid () || region.width () < 64 || region.height () < 64) {
			break;
		}
		int idx = work[k];
		if (idx == -1 || !is_file_at (idx))
		{
			break;
		}
		auto &entry = m_model.vec[idx];

		QRect at;
		/* Which side of the region the page is taken from.  */
		bool chop_left;

		if (natural) {
			/* Unscaled: own size, run out left-to-right by the same strip removal as
			   the scaled path.  */
			QSize nat = natural_size (idx);
			if (nat.isEmpty ()) {
				k++;	/* nothing to place: move on to the next slot */
				continue;
			}
			if (nat.width () > region.width ()) {
				break;
			}
			at = QRect (region.topLeft (), nat);
			chop_left = true;
		} else {
			QSize want = size_for_image (entry, true, region.size ()) / dpr;
			if (want.isEmpty ()) {
				k++;
				continue;
			}
			want = want.boundedTo (region.size ());
			if (want.isEmpty ()) {
				k++;
				continue;
			}

			/* A fitted page fully spans its region in one direction, so removing exactly
			   that strip consumes it and nothing else -- the leftover stays a plain
			   rectangle.  */
			chop_left = want.height () >= region.height ();

			/* Compare the size we'd give it to both its original size and to the size it
			   would have as the main image. Stop (or skip) if it would be getting too small.  */
			QSize as_main = size_for_image (entry, false, vs) / dpr;
			double am = std::max( 1.0, as_main.width () * (double)as_main.height () );
			double here = want.width () * (double)want.height ();
			/* Source pixels rather than natural_size (), which applies m_free_scale; that belongs
			   to the unscaled setting only and would make this test mean something else here.  */
			QSize src_sz = source_size (entry) / dpr;
			double src = std::max( 1.0, src_sz.width() * (double)src_sz.height() );
			bool near_natural = here * 100.0 >= src * MULTI_NAT_PCT;
			bool near_main = here * 100.0 >= am * MULTI_MIN_PCT;
			if (!near_natural && !near_main) {
				if (tail > k)
					assert( work[tail] != -1);

				if (can_skip && tail > k) {
					work[k] = work[tail];
					work[tail] = -1;
					tail--;
					continue;
				}
				break;
			}

			at = QRect (region.topLeft (), want);
		}

		/* Across its direction of travel: unscaled pages take the batch's framing rule, main
		   included.  Scaled ones centre inside their own strip instead -- the region shrinks as a
		   run progresses, so after a page or two the main image's midline no longer bears on it.
		   (An unscaled batch always sits beside the main image; spare_inset_x guards that.) */
		if (natural && spare_inset_x)
			at.moveTop (frame_top (at.height ()));
		else if (chop_left)
			at.moveTop (region.y () + qMax (0, (region.height () - at.height ()) / 2));
		else
			at.moveLeft (region.x () + qMax (0, (region.width () - at.width ()) / 2));

		/* Reuse is pure size identity -- the same test rescale_extra () applies before it
		   accepts a pixmap: every setting that shapes the render (scale mode, free scale,
		   dpr) changes the requested target, so equal size means an identical request.
		   Position is irrelevant to a pixmap; rot/mirror/cspace are re-checked when the slot
		   fetches its image. */
		QSize want_sz = image_render_size (m_model.vec[idx], scale_idx, m_free_scale,
						     at.size (), dpr);
		bool reuse = prev_idx[k] == idx && !prev_img[k].isNull ()
			    && want_sz == QSize (prev_img[k].width (), prev_img[k].height ());

		res.rect [k] = at;
		if (reuse)
			res.img[k] = prev_img[k];

		last_k = k;
		last_dir = chop_left ? 2 : 1;
		if (run_k0 < 0 || run_dir != last_dir) {
			run_k0 = k;
			run_dir = last_dir;
			/* Anchor on the trailing edge of whatever precedes the batch -- previous page,
			   or the main image where this axis starts at its inset edge -- gap included, so
			   all gaps come out equal instead of the leading one carrying the whole leftover.
			   Region origin minus the gap is that trailing edge: every strip removal moves
			   it and carries the gap.  */
			bool lead = chop_left ? (region.x () != spare.x () || spare_inset_x)
						 : (region.y () != spare.y () || !spare_inset_x);
			int o0 = chop_left ? region.x () : region.y ();
			run_o0 = lead ? o0 - gap : o0;
			run_s0 = (chop_left ? region.width () : region.height ()) + (lead ? gap : 0);
		}

		/* Remove the strip the page spans, plus the gap, and carry on with what is
		   left.  The gap only ever lands between two pages: the first one sits flush
		   against the main image, because the region was inset once at the start.  */
		if (chop_left)
			region = QRect (region.x () + at.width () + gap, region.y (),
							region.width () - at.width () - gap, region.height ());
		else
			region = QRect (region.x (), region.y () + at.height () + gap, region.width (),
							region.height () - at.height () - gap);
		k++;
	}
	/* Re-space the final run evenly over its span: n pages leave spare_along for the gaps
	   around and between them.  Only travel direction moves; each page's perpendicular
	   position was settled when it was placed.

	   AlignCenter interferes only when content falls short of the far viewport edge along this
	   axis, since it centres the widget as a whole -- hence the bounding-box test against
	   everything placed:

	   - Reaches: nothing shifts, gaps show exactly as computed, and the slack past the last
	     page is a real margin at the viewport edge.  n+1 shares make every gap alike, integer
	     remainder piled into the trailing one.

	   - Falls short: that leftover t splits under centring into two outer margins of t/2 while
	     inner gaps keep their size; matching them needs t worth twice a gap, so n+2 shares --
	     which land t at exactly 2g and every visible border at g.  */
	if (run_k0 >= 0 && last_k >= run_k0) {
		int n = last_k - run_k0 + 1;
		int taken = 0;
		for (int k = run_k0; k <= last_k; k++)
			if (res.order[k] != -1)
				taken += run_dir == 2 ? res.rect[k].width ()
									  : res.rect[k].height ();
		QRect box = res.main_rect;
		for (int k = 0; k < MAX_EXTRA; k++)
			if (res.order[k] != -1)
				box = box.united (res.rect[k]);
		bool reaches = run_dir == 2 ? box.width () >= vs.width ()
								: box.height () >= vs.height ();
		int spare_along = run_s0 - taken;
		int g = spare_along / (n + 1 + (reaches ? 0 : 1));
		if (g > 0) {
			int at = run_o0 + g;
			for (int k = run_k0; k <= last_k; k++) {
				if (res.order[k] == -1)
					continue;
				QRect &r = res.rect[k];
				int span = run_dir == 2 ? r.width () : r.height ();
				if (run_dir == 2)
					r.moveLeft (at);
				else
					r.moveTop (at);
				at += span + g;
			}
		}
	}
	for (int k = 0; k < MAX_EXTRA; k++)
		res.order[k] = work[k];

	return res;
}

/* The single point where a placement becomes member state: every slot is written wholesale,
   so nothing from an earlier pass can survive into the paint below.  A placed slot without a
   pixmap gets its render requested here, for exactly the rect it will display. */
void MainWindow::commit_layout (const extra_placement &p)
{
	/* restart_render () pops the queue back-first, so enqueue downward and let slot 0 -- the
	   largest page of the batch -- reach it first; the main image jumps ahead via its own
	   rotate-to-back. */
	for (int k = MAX_EXTRA - 1; k >= 0; k--) {
		m_extra_idx[k] = p.order [k];
		m_extra_rect[k] = p.rect[k];
		m_extra_img[k] = p.img[k];
		if (!p.rect[k].isEmpty () && p.img[k].isNull ())
			enqueue_render (p.order [k], false, true, p.rect[k].size ());
	}
}

void MainWindow::do_layout ()
{
	double dpr = devicePixelRatio ();
	QSize vs = ui->scrollArea->viewport ()->size ();

	if (m_idx == -1 || m_qimg.isNull ()) {
		for (int k = 0; k < MAX_EXTRA; k++) {
			m_extra_rect[k] = QRect ();
			m_extra_img[k] = QImage ();
		}
		ui->imageView->clear ();
		return;
	}

	if (!m_multi_view) {
		QSize main_sz = m_qimg.size () / dpr;
		std::vector<placed_image> placed ({ { main_image_for_layout (),
						  QRect (QPoint (0, 0), main_sz) } });
		for (int k = 0; k < MAX_EXTRA; k++) {
			m_extra_rect[k] = QRect ();
			m_extra_img[k] = QImage ();
		}
		ui->imageView->set_images (placed);
		ui->imageView->resize (main_sz);
		return;
	}

	extra_placement p = place_extras (vs, dpr);

	commit_layout (p);

	std::vector<placed_image> placed;
	placed.push_back ({ main_image_for_layout (), p.main_rect });

	/* Paint whatever we already have for the extras.  An extra whose render has not come
	   back yet is simply omitted for now; slot_render_complete brings it in.  */
	for (int k = 0; k < MAX_EXTRA; k++) {
		if (m_extra_idx[k] == -1 || m_extra_img[k].isNull ())
			continue;
		QSize esz = m_extra_img[k].size () / dpr;
		if (esz.isEmpty ())
			continue;
		QRect at = m_extra_rect[k];
		/* Hard guarantee against overlap: the view draws at the pixmap's own size, so a
		   pixmap left over from a previous scale mode must not be drawn until it has been
		   re-rendered for the rect it now occupies.  */
		if (esz.width () > at.width () || esz.height () > at.height ()) {
			continue;
		}
		placed.push_back ({ m_extra_img[k], at });
	}

	ui->imageView->set_images (placed);
	QSize total = placed.empty () ? QSize () : placed[0].rect.size ();
	for (auto &p: placed) {
		QPoint br = p.rect.bottomRight ();
		total = total.expandedTo (QSize (br.x (), br.y ()));
	}
	/* AlignCenter centres a widget smaller than the viewport, sliding every page below where
	   place_extras () put it -- which undoes unscaled mode's viewport centring.  Padding to
	   the viewport height when short makes the computed positions the visible ones. */
	if (m_multi_view && ui->scaleComboBox->currentIndex () == 0
	    && total.height () < vs.height ())
		total.setHeight (vs.height ());
	ui->imageView->resize (total);
}


void MainWindow::scale_changed (int idx)
{
	Qt::ScrollBarPolicy hpol = idx == 0 ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff;
	Qt::ScrollBarPolicy vpol = idx < 2 ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff;
	if (idx == 0 && m_free_scale > 1)
		hpol = vpol = Qt::ScrollBarAsNeeded;
	ui->scrollArea->setVerticalScrollBarPolicy (vpol);
	ui->scrollArea->setHorizontalScrollBarPolicy (hpol);
	{
		bool_changer bc (m_inhibit_updates, true);
		ui->scaleComboBox->setCurrentIndex (idx);
	}
//	printf ("scale changed %d\n", idx);

	rescale_current ();
}

void MainWindow::rotate (int r)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	img *img = entry.images.get ();
	if (img == nullptr || img->on_disk.isNull ())
		return;

	entry.tweaks.rot += r;
	if (entry.tweaks.rot < 0)
		entry.tweaks.rot += 360;
	else if (entry.tweaks.rot >= 360)
		entry.tweaks.rot -= 360;

	send_tweaks_to_db (entry);
	rescale_current ();
}

void MainWindow::mirror (bool vertical)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	img *img = entry.images.get ();
	if (img == nullptr || img->on_disk.isNull ())
		return;

	entry.tweaks.mirrored = !entry.tweaks.mirrored;
	if (vertical)
		entry.tweaks.rot += 180;
	if (entry.tweaks.rot >= 360)
		entry.tweaks.rot -= 360;

	send_tweaks_to_db (entry);
	rescale_current ();
}

void MainWindow::update_wbcol_button (QColor col)
{
	QPixmap p (32, 32);
	p.fill (linear_to_srgb (col));
	QIcon i (p);
	ui->wbColButton->setIcon (i);
}

/* Values were changed: Ensure UI elements correspond to the current values.  */
void MainWindow::update_tweaks_ui (const dir_entry &entry)
{
	bool_changer bc (m_inhibit_updates, true);
	ui->blackSlider->setValue (entry.tweaks.blacklevel);
	ui->brightSlider->setValue (entry.tweaks.brightness);
	ui->gammaSlider->setValue (entry.tweaks.gamma);
	ui->satSlider->setValue (entry.tweaks.sat);
	ui->cspaceComboBox->setCurrentIndex (entry.tweaks.cspace_idx);
	update_wbcol_button (entry.tweaks.white);
}

void MainWindow::clear_lru ()
{
	while (m_lru != nullptr) {
		auto *p = m_lru;
		m_lru = p->lru_next;
		p->lru_pprev = nullptr;
		p->lru_next = nullptr;
	}
}

void MainWindow::add_to_lru (dir_entry &entry)
{
	if (entry.lru_pprev != nullptr)
		return;
	if (m_lru)
		m_lru->lru_pprev = &entry.lru_next;
	entry.lru_next = m_lru;
	entry.lru_pprev = &m_lru;
	m_lru = &entry;
}

void MainWindow::enable_file_actions (bool on)
{
	ui->action_SaveAs->setEnabled (on);
	ui->action_Rename->setEnabled (on);
	ui->action_Delete->setEnabled (on);
}

bool MainWindow::switch_to (int idx)
{
	if (m_idx == idx)
		return true;

	/* The current image must not be on the LRU list.  */
	if (m_idx != -1) {
		auto &old_entry = m_model.vec[m_idx];
		assert (old_entry.lru_pprev == nullptr);
		add_to_lru (old_entry);
	}

	{
		bool_changer bc (m_inhibit_updates, true);
		QItemSelectionModel *sel = ui->fileView->selectionModel ();
		auto mmidx = m_model.index (idx);
		sel->select (mmidx, QItemSelectionModel::Current | QItemSelectionModel::ClearAndSelect);
		ui->fileView->scrollTo (mmidx);
	}

	m_idx = idx;
	stop_animation ();

	enable_file_actions (idx != -1);

	auto &entry = m_model.vec[m_idx];
	entry.lru_remove ();
	QString n = load (idx);
	if (n.isEmpty ()) {
		enable_file_actions (false);
		ui->sizeLabel->setText ("");
		return false;
	}
	double v = m_cur_img_size;
	double kib = v / 1024;
	double mib = kib / 1024;
	if (v < 10000)
		ui->sizeLabel->setText (QString::number (m_cur_img_size));
	else if (kib < 10000)
		ui->sizeLabel->setText (QString::number (kib, 'f', 1) + " KiB");
	else if (mib < 10000)
		ui->sizeLabel->setText (QString::number (mib, 'f', 1) + " MiB");
	else
		ui->sizeLabel->setText (QString::number (mib / 1024, 'f', 1) + " GiB");

	update_tweaks_ui (entry);
	setWindowTitle (QString (PACKAGE) + " (experiment): " + n);
//	printf ("switch_to\n");
	rescale_current ();
	choose_extras ();
	/* After rescale_current, so the first frame is scaled against a fresh m_qimg.  */
	start_animation (idx);
	QScrollBar *hsb = ui->scrollArea->horizontalScrollBar ();
	QScrollBar *vsb = ui->scrollArea->verticalScrollBar ();
	hsb->setValue (0);
	vsb->setValue (0);
	return true;
}

void MainWindow::update_selection ()
{
	if (m_inhibit_updates)
		return;

	QItemSelectionModel *sel = ui->fileView->selectionModel ();
	const QModelIndexList &selected = sel->selectedRows ();
	if (selected.length () == 1) {
		QModelIndex i = selected.first ();
		switch_to (i.row ());
	}
}

void MainWindow::files_doubleclick ()
{
	QItemSelectionModel *sel = ui->fileView->selectionModel ();
	const QModelIndexList &selected = sel->selectedRows ();
	if (selected.length () == 1) {
		QModelIndex i = selected.first ();
		int idx = i.row ();
		if (idx < 0 || idx >= m_model.vec.size ())
			return;
		if (!m_model.vec[idx].isdir)
			return;
		QDir newd = m_cwd;
		if (!newd.cd (m_model.vec[idx].name) || !newd.exists () || !newd.isReadable ())
			return;
		discard_entries ();
		m_cwd = newd;
		scan_cwd ();
	}
}

void MainWindow::slot_rescan (bool)
{
	QString cur;
	if (m_idx != -1) {
		auto &entry = m_model.vec[m_idx];
		if (!entry.isdir) {
			cur = entry.name;
		}
	}
	discard_entries ();
	int idx = scan_cwd (cur);
	if (idx != -1)
		switch_to (idx);
}

void MainWindow::slot_rename (bool)
{
	QString cur;
	if (m_idx == -1)
		/* Shouldn't happen.  */
		return;
	auto &entry = m_model.vec[m_idx];
	RenameDialog dlg (this, &entry);
	if (dlg.exec ()) {
		if (!m_individual_files)
			slot_rescan ();
	}
}

void MainWindow::slot_delete (bool)
{
	QString cur;
	if (m_idx == -1)
		/* Shouldn't happen.  */
		return;
	auto &entry = m_model.vec[m_idx];
	QMessageBox mb (QMessageBox::Question, tr ("Really delete file"),
			tr ("Do you really want to delete \"%1\" in directory \"%2\"?").arg (entry.name).arg(entry.dir.absolutePath ()),
			QMessageBox::Yes | QMessageBox::No);
	if (mb.exec () != QMessageBox::Yes)
		return;

	if (entry.dir.remove (entry.name)) {
		update_model_gen ();
		clear_lru ();
		int idx = m_idx;
		{
			bool_changer bc (m_inhibit_updates, true);
			m_model.removeRows (idx, 1);
		}
		m_idx = -1;
		stop_animation ();
		update_selection ();
	} else
		QMessageBox::warning (this, PACKAGE, tr ("The delete operation failed."));
}

void MainWindow::next_image (bool)
{
	if (m_idx == -1)
		return;

	int next = m_idx;
	while (next + 1 < m_model.vec.size ()) {
		next++;
		if (switch_to (next))
			break;
	}
	// Prefetch for faster display when cycling through images.
	if (next + 1 < m_model.vec.size ()) {
		next++;
		add_to_lru (m_model.vec[next]);
		enqueue_render (next, false, true, viewport_size ());
	}
}

void MainWindow::prev_image (bool)
{
	if (m_idx == -1)
		return;

	int prev = m_idx;
	while (prev > 0) {
		prev--;
		if (m_model.vec[prev].isdir)
			return;
		if (switch_to (prev))
			break;
	}
	// Prefetch for faster display when cycling through images.
	if (prev > 0) {
		prev--;
		if (m_model.vec[prev].isdir)
			return;
		add_to_lru (m_model.vec[prev]);
		enqueue_render (prev, false, true, viewport_size ());
	}
}

void MainWindow::slide_elapsed ()
{
	if (!m_sliding)
		return;

	/* One tick: choose the next main image, then let switch_to () bring its batch along.
	   Nothing here loads, decodes or lays anything out itself -- it only says which image
	   comes next, so there is exactly one place where a slide show can differ from browsing.  */
	int next = -1;
	if (is_file_at (m_idx)) {
		next = m_rand_main ? pick_random_main () : next_file_after (m_idx);
	}

	if (next != -1 && next != m_idx && !switch_to (next))
		next = -1;

	/* Whatever happened -- a pick, a single-file directory, a load that failed -- the show
	   carries on running.  */
	restart_render ();
	m_slide_timer.start (ui->slideTimeSpinBox->value ());
}

void MainWindow::start_slideshow (bool)
{
	if (!m_sliding)
	{
		m_state_before_slide = windowState ();
		wait_for_settled (true);
		setWindowState (Qt::WindowFullScreen);
	}
	m_sliding = true;
	m_slide_timer.stop ();
	slide_elapsed ();
}

void MainWindow::stop (bool)
{
	m_sliding = false;
	/* Coming back out of fullscreen makes the same two-step transition in reverse, so it is
	   held off in exactly the same way.  */
	wait_for_settled (false);
	setWindowState (m_state_before_slide);
	m_slide_timer.stop ();
}

/* Mark a window-state change as under way and lay out again once it has finished.

   The WM does not swap straight from maximized to fullscreen: the window is first put back
   at its restored size and then re-mapped covering everything, so there are two geometries to
   see.  Laying out for the first of them means rendering a whole batch -- possibly six pages,
   each re-rendered because every rect just changed -- at a size that is already wrong, and only
   throwing it away a frame later.  Holding off until the state settles is what stops the
   intermediate geometry ever being laid out for.

   The timer is the safety net: if the WM never reports the change we asked for (a compositor
   refusing fullscreen, an unmanaged window) then holding forever would leave the batch at a
   stale size with no way to recover except resizing by hand.  */
void MainWindow::wait_for_settled (bool fullscreen)
{
	m_want_fullscreen = fullscreen;
	if (state_settled ())
		/* Nothing for the WM to do -- already fullscreen, or stopping from a plain window. */
		return;
	m_settling = true;
	m_settle_timer.stop ();
	m_settle_timer.start (500);
}

/* Has the state we asked for arrived?  Intermediate geometries report neither, so this is only
   ever false while there is something to wait for.  */
bool MainWindow::state_settled () const
{
	const bool full = windowState ().testFlag (Qt::WindowFullScreen);
	return m_want_fullscreen ? full : !full;
}

/* One event, one question: did the change we asked for land?  Qt reports every state change,
   including the ones that are not ours, so anything else is ignored rather than treated as an
   answer.  Whatever is queued up meanwhile gets laid out here and once, at the real size.  */
void MainWindow::changeEvent (QEvent *e)
{
	QMainWindow::changeEvent (e);
	if (!m_settling || e->type () != QEvent::WindowStateChange)
		return;

	if (!state_settled ())
		return;

	m_settling = false;
	m_settle_timer.stop ();
	perform_resizes ();
}

void MainWindow::perform_resizes ()
{
	/* rescale_current () returns early when there is nothing to re-render -- scaling off, or render
	   already the right size -- and do_layout () then never runs.  Enlarging a rect alone is
	   enough to invalidate a cached page (see do_layout), so the layout has to happen whatever
	   the rescale decided.  */
	if (m_settling) {
		return;
	}

	rescale_current ();
}

void MainWindow::sync_to_db ()
{
	if (m_db_queue.isEmpty ())
		return;
	m_db.transaction ();

	// qDebug () << "transaction:";
	QSqlQuery q (m_db);
	while (!m_db_queue.isEmpty ()) {
		QString s = m_db_queue.takeFirst ();
		// qDebug () << "  " + s;
		q.exec (s);
	}
	m_db.commit ();
}

void MainWindow::send_tweaks_to_db (const dir_entry &entry)
{
	QString str = entry.tweaks.to_string ();
	QSqlQuery q (m_db);
	QString qstr;
	if (str.isNull ())
		qstr = QString ("delete from img_tweaks where md5 = '%1'").arg (entry.hash);
	else
		qstr = QString ("replace into img_tweaks(md5, tweaks) values('%1', '%2')").arg (entry.hash, str);
	if (m_db_queue.isEmpty ())
		m_db_timer.start ();
	m_db_queue << qstr;
}

void MainWindow::update_adjustments ()
{
	if (m_inhibit_updates || m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;

	entry.tweaks.brightness = ui->brightSlider->value ();
	entry.tweaks.blacklevel = ui->blackSlider->value ();
	entry.tweaks.gamma = ui->gammaSlider->value ();
	entry.tweaks.sat = ui->satSlider->value ();
	entry.tweaks.cspace_idx = ui->cspaceComboBox->currentIndex ();

	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::do_autoblack (bool)
{
	if (m_idx == -1)
		return;

	Renderer *r = m_renderer;
	/* Ensure the current job is complete so that we have the necessary data.  */
	r->completion_sem.acquire ();
	r->completion_sem.release ();

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	// printf ("min %d %d %d %d\n", entry.images->l_minr, entry.images->l_ming, entry.images->l_minb, entry.images->l_minavg);
#if 0
	ui->blackSlider->setValue (std::min ({ entry.images->l_minr, entry.images->l_ming, entry.images->l_minb }) / 256);
#else
	ui->blackSlider->setValue (entry.images->l_minavg / 256);
#endif
}

void MainWindow::do_copy (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	m_copied_tweaks = entry.tweaks;
}

void MainWindow::do_paste (const img_tweaks &source)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	bool changed = false;
	if (ui->pasteBriteCheckBox->isChecked ()) {
		changed |= entry.tweaks.brightness != source.brightness;
		entry.tweaks.brightness = source.brightness;
	}
	if (ui->pasteBCheckBox->isChecked ()) {
		changed |= entry.tweaks.blacklevel != source.blacklevel;
		entry.tweaks.blacklevel = source.blacklevel;
	}
	if (ui->pasteGCheckBox->isChecked ()) {
		changed |= entry.tweaks.gamma != source.gamma;
		entry.tweaks.gamma = source.gamma;
	}
	if (ui->pasteSCheckBox->isChecked ()) {
		changed |= entry.tweaks.sat != source.sat;
		entry.tweaks.sat = source.sat;
	}
	if (ui->pasteCSCheckBox->isChecked ()) {
		changed |= entry.tweaks.cspace_idx != source.cspace_idx;
		entry.tweaks.cspace_idx = source.cspace_idx;
	}
	if (ui->pasteWBCheckBox->isChecked ()) {
		changed |= entry.tweaks.white != source.white;
		entry.tweaks.white = source.white;
	}
	update_tweaks_ui (entry);
	if (changed) {
		send_tweaks_to_db (entry);
		enqueue_render (m_idx, true, false, viewport_size ());
	}
}

void MainWindow::clear_wb (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	if (entry.tweaks.white == Qt::white)
		return;
	update_wbcol_button (Qt::white);
	entry.tweaks.white = Qt::white;
	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::choose_wb_color (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;

	QColor oldc = entry.tweaks.white;
	QColorDialog dlg (linear_to_srgb (oldc), this);
	dlg.setCurrentColor (linear_to_srgb (oldc));
	dlg.setWindowTitle (tr ("Choose white balance color"));
	// dlg.setOption (QColorDialog::DontUseNativeDialog);
	connect (&dlg, &QColorDialog::currentColorChanged,
		 [this, &entry] (QColor c)
		 {
			 entry.tweaks.white = srgb_to_linear (c);
			 enqueue_render (m_idx, true, false, viewport_size ());
			 restart_render ();
		 });
	if (!dlg.exec ()) {
		entry.tweaks.white = oldc;
		enqueue_render (m_idx, true, false, viewport_size ());
		restart_render ();
	} else {
		update_wbcol_button (entry.tweaks.white);
		send_tweaks_to_db (entry);
	}
}

void MainWindow::clear_black (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	if (entry.tweaks.blacklevel == 0)
		return;
	{
		bool_changer bc (m_inhibit_updates, true);
		entry.tweaks.blacklevel = 0;
		ui->blackSlider->setValue (0);
	}
	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::clear_brightness (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	if (entry.tweaks.brightness == 0)
		return;
	{
		bool_changer bc (m_inhibit_updates, true);
		entry.tweaks.brightness = 0;
		ui->brightSlider->setValue (0);
	}
	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::clear_gamma (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	if (entry.tweaks.gamma == 0)
		return;
	{
		bool_changer bc (m_inhibit_updates, true);
		entry.tweaks.gamma = 0;
		ui->gammaSlider->setValue (0);
	}
	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::clear_sat (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	if (entry.tweaks.sat == 0)
		return;
	{
		bool_changer bc (m_inhibit_updates, true);
		entry.tweaks.sat = 0;
		ui->satSlider->setValue (0);
	}
	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::clear_cspace (bool)
{
	if (m_idx == -1)
		return;

	auto &entry = m_model.vec[m_idx];
	if (entry.images.get () == nullptr || entry.images->on_disk.isNull ())
		return;
	if (entry.tweaks.cspace_idx == 0)
		return;
	{
		bool_changer bc (m_inhibit_updates, true);
		entry.tweaks.cspace_idx = 0;
		ui->cspaceComboBox->setCurrentIndex (0);
	}
	send_tweaks_to_db (entry);
	enqueue_render (m_idx, true, false, viewport_size ());
}

void MainWindow::keyPressEvent (QKeyEvent *e)
{
	switch (e->key ())
	{
		case Qt::Key_Alt:
			menuBar ()->show ();
			break;

		case Qt::Key_A:
			/* Toggle animation.  Space and 'b' are already forward/back, so 'a' is the
			   free mnemonic.  With something playing it pauses/resumes; with nothing
			   playing it turns GIFs on or off for the ones navigated to next.  */
			if (m_movie) {
				m_anim_paused = !m_anim_paused;
				if (m_anim_paused) {
					m_movie->stop ();
					setStatusTip (tr ("Animation paused"));
				} else {
					m_movie->start ();
					slot_movie_frame ();
					setStatusTip (tr ("Animation playing"));
				}
			} else {
				m_animate_gifs = !m_animate_gifs;
				if (!m_animate_gifs)
					stop_animation ();
				else if (m_idx != -1)
					start_animation (m_idx);
				setStatusTip (m_animate_gifs ? tr ("Animated GIFs on")
									 : tr ("Animated GIFs off"));
			}
			break;

		default:
			break;
	}
	QMainWindow::keyPressEvent (e);
}

void MainWindow::keyReleaseEvent (QKeyEvent *e)
{
	switch (e->key ())
	{
		case Qt::Key_Alt:
			if (!ui->action_ShowMenubar->isChecked ())
				menuBar ()->hide ();
			break;

		default:
			break;
	}
	QMainWindow::keyPressEvent (e);
}

void MainWindow::restore_geometry ()
{
	QSettings settings;
	restoreState (QByteArray::fromBase64 (settings.value("mainwin/windowState").toByteArray()));
	restoreGeometry (QByteArray::fromBase64 (settings.value("mainwin/geometry").toByteArray()));
	if (settings.contains("mainwin/scaleState"))
		ui->scaleComboBox->setCurrentIndex (settings.value("mainwin/scaleState").toBool () ? 2 : 0);
	if (settings.contains("mainwin/showmenu"))
		ui->action_ShowMenubar->setChecked (settings.value("mainwin/showmenu").toBool ());
	if (settings.contains("mainwin/maximized"))
		ui->action_ShowMenubar->setChecked (settings.value("mainwin/showmenu").toBool ());
}

void MainWindow::closeEvent (QCloseEvent *event)
{
	stop_animation ();
	m_slide_timer.stop ();
	m_resize_timer.stop ();
	m_db_timer.stop ();
	sync_to_db ();

	QSettings settings;
	settings.setValue ("mainwin/geometry", saveGeometry ().toBase64());
	settings.setValue ("mainwin/windowState", saveState ().toBase64());
	settings.setValue ("mainwin/showmenu", ui->action_ShowMenubar->isChecked ());
	settings.setValue ("mainwin/scaleState", ui->scaleComboBox->currentIndex () != 0);
	if (isMaximized())
	{
		settings.setValue ("mainwin/maximized", true );
	}
	QMainWindow::closeEvent (event);
}

void MainWindow::prefs ()
{
	PrefsDialog dlg (this);
	if (dlg.exec ()) {
		/* The dialog writes straight to QSettings, so re-read them here too.  Without
		   this the multi-image options (and max_shown / min_pct) stayed stale until
		   the next restart, which made the new checkboxes look broken.  */
		update_background ();
		load_config ();
		do_layout ();
	}
}

/* Don't do this in the constructor to avoid threads going active before it's finished.  */
void MainWindow::perform_setup ()
{
	m_resize_timer.setSingleShot (true);
	connect (&m_resize_timer, &QTimer::timeout, this, &MainWindow::perform_resizes);

	/* If the state never settles -- a compositor that ignores the request, a window manager that
	   reports nothing -- give up waiting and lay out anyway.  Half a second is long enough for
	   every WM transition to have been reported and short enough not to be noticed as a pause,
	   and the layout it performs then replaces whatever stale one the slide show started from. */
	m_settle_timer.setSingleShot (true);
	connect (&m_settle_timer, &QTimer::timeout, [this] () {
		if (!m_settling)
			return;
		m_settling = false;
		perform_resizes ();
	});

	for (int i = 0; i < m_model.vec.size (); i++)
		if (!m_model.vec[i].isdir) {
			switch_to (i);
			break;
		}
}

MainWindow::MainWindow (const QStringList &files)
	: ui (new Ui::MainWindow), m_db (QSqlDatabase::database (PACKAGE))
{
	/* No slot shows anything yet.  int members start indeterminate, and do_layout () may
	   run on a resize before the first switch_to (); it must not mistake such garbage for
	   an occupied slot holding some file index. */
	m_extra_idx.fill (-1);

	ui->setupUi (this);

	ui->action_ShowMenubar->setChecked (true);
	enable_file_actions (false);

	restore_geometry ();

	menuBar ()->setVisible (ui->action_ShowMenubar->isChecked ());
	statusBar ()->hide ();
	start_threads ();

	if (files.size () <= 1) {
		QString f (files.empty () ? "." : files[0]);
		QFileInfo fi (f);
		if (fi.exists () && fi.isDir ())
			scan (f);
	}
	for (auto f: files) {
		QFileInfo fi (files[0]);
		if (fi.exists () && !fi.isDir ()) {
			m_individual_files = true;
			scan (f);
		}
	}

	// Not ready
	ui->linksWidget->hide ();

	ui->fileView->setModel (&m_model);
	connect (ui->fileView->selectionModel (), &QItemSelectionModel::selectionChanged,
		 [this] (const QItemSelection &, const QItemSelection &) { update_selection (); });
	connect (ui->fileView, &ClickableListView::doubleclicked, this, &MainWindow::files_doubleclick);

	m_setup_timer.setSingleShot (true);
	connect (&m_setup_timer, &QTimer::timeout, this, &MainWindow::perform_setup);
	m_setup_timer.start (10);

	m_slide_timer.setSingleShot (true);
	connect (&m_slide_timer, &QTimer::timeout, this, &MainWindow::slide_elapsed);

	m_db_timer.setInterval (3000);
	connect (&m_db_timer, &QTimer::timeout, this, &MainWindow::sync_to_db);

	/* Multi-image options.  Must come before anything that lays images out.  */
	load_config ();

	connect (ui->multiViewCheck, &QCheckBox::toggled,
		 this, &MainWindow::view_controls_toggled);
	connect (ui->randMainCheck, &QCheckBox::toggled,
		 this, &MainWindow::view_controls_toggled);
	connect (ui->randExtrasCheck, &QCheckBox::toggled,
		 this, &MainWindow::view_controls_toggled);

	connect (ui->scrollArea, &SizeScrollArea::resized, [this] () { m_resize_timer.start (10); });

	connect (ui->scrollArea, &SizeScrollArea::mouse_event, this, &MainWindow::image_mouse_event);
	connect (ui->scrollArea, &SizeScrollArea::wheel_event, this, &MainWindow::image_wheel_event);

	ui->action_Rescan->setEnabled (!m_individual_files);
	connect (ui->action_SaveAs, &QAction::triggered, this, &MainWindow::slot_save_as);
	connect (ui->action_Rescan, &QAction::triggered, this, &MainWindow::slot_rescan);
	connect (ui->action_Rename, &QAction::triggered, this, &MainWindow::slot_rename);
	connect (ui->action_Delete, &QAction::triggered, this, &MainWindow::slot_delete);

	connect (ui->action_Next, &QAction::triggered, this, &MainWindow::next_image);
	connect (ui->action_Prev, &QAction::triggered, this, &MainWindow::prev_image);
	connect (ui->action_Slideshow, &QAction::triggered, this, &MainWindow::start_slideshow);

	connect (ui->action_Stop, &QAction::triggered, this, &MainWindow::stop);

	connect (ui->action_ShowMenubar, &QAction::toggled, [&] (bool v) { menuBar ()->setVisible (v); });

	connect (ui->wbColButton, &QPushButton::clicked, this, &MainWindow::choose_wb_color);
	connect (ui->wbClearButton, &QPushButton::clicked, this, &MainWindow::clear_wb);
	connect (ui->blackClearButton, &QPushButton::clicked, this, &MainWindow::clear_black);
	connect (ui->gammaClearButton, &QPushButton::clicked, this, &MainWindow::clear_gamma);
	connect (ui->satClearButton, &QPushButton::clicked, this, &MainWindow::clear_sat);
	connect (ui->brightClearButton, &QPushButton::clicked, this, &MainWindow::clear_brightness);
	connect (ui->csClearButton, &QPushButton::clicked, this, &MainWindow::clear_cspace);
	connect (ui->blackAutoButton, &QPushButton::clicked, this, &MainWindow::do_autoblack);
	connect (ui->brightSlider, &QSlider::valueChanged, [this] (int) { update_adjustments (); });
	connect (ui->blackSlider, &QSlider::valueChanged, [this] (int) { update_adjustments (); });
	connect (ui->gammaSlider, &QSlider::valueChanged, [this] (int) { update_adjustments (); });
	connect (ui->satSlider, &QSlider::valueChanged, [this] (int) { update_adjustments (); });
	connect (ui->tweaksGroupBox, &QGroupBox::toggled, [this] (bool) { update_adjustments (); });
	void (QComboBox::*cic) (int) = &QComboBox::currentIndexChanged;
	connect (ui->cspaceComboBox, cic, [this] (int idx) { update_adjustments (); });

	connect (ui->action_Copy, &QAction::triggered, this, &MainWindow::do_copy);
	connect (ui->copyButton, &QPushButton::clicked, this, &MainWindow::do_copy);
	connect (ui->action_Paste, &QAction::triggered, [this] (bool) { do_paste (m_copied_tweaks); });
	connect (ui->pasteButton, &QPushButton::clicked, [this] (bool) { do_paste (m_copied_tweaks); });
	connect (ui->clearAllButton, &QPushButton::clicked, [this] (bool) { do_paste (m_no_tweaks); });

	connect (ui->action_Preferences, &QAction::triggered, this, &MainWindow::prefs);
	connect (ui->action_Quit, &QAction::triggered, this, &MainWindow::close);

	connect (ui->action_About, &QAction::triggered, this, &MainWindow::help_about);
	connect (ui->action_AboutQt, &QAction::triggered, [this] (bool) { QMessageBox::aboutQt (this); });

	connect (ui->action_RCW, &QAction::triggered, [this] (bool) { rotate (90); });
	connect (ui->action_RCCW, &QAction::triggered, [this] (bool) { rotate (-90); });
	connect (ui->action_MH, &QAction::triggered, [this] (bool) { mirror (false); });
	connect (ui->action_FV, &QAction::triggered, [this] (bool) { mirror (true); });

	connect (ui->action_Scale, &QAction::triggered,
		 [this] (bool)
		 {
			 int idx = ui->scaleComboBox->currentIndex ();
			 idx = (idx + 1) % 3;
			 m_free_scale = 1;
			 ui->scaleComboBox->setCurrentIndex (idx);
		 });
	connect (ui->action_DSize, &QAction::triggered,
		 [this] (bool)
		 {
			 m_free_scale *= 2;
			 scale_changed (0);
		 });
	connect (ui->action_HSize, &QAction::triggered,
		 [this] (bool)
		 {
			 m_free_scale /= 2;
			 scale_changed (0);
		 });
	connect (ui->action_ZReset, &QAction::triggered,
		 [this] (bool)
		 {
			 m_free_scale = 1;
			 scale_changed (0);
		 });
	connect (ui->scaleComboBox, cic, this, &MainWindow::scale_changed);

	scale_changed (ui->scaleComboBox->currentIndex ());

	QAction *view_first = ui->menu_View->actions().at(0);
	QAction *fa = ui->filesDock->toggleViewAction ();
	QAction *ta = ui->toolsDock->toggleViewAction ();
	ui->menu_View->insertAction (view_first, fa);
	ui->menu_View->insertAction (view_first, ta);
	fa->setShortcut(Qt::Key_F);
	ta->setShortcut(Qt::Key_T);

	addActions ({ ui->action_Quit, ui->action_Rename, ui->action_Delete, ui->action_Rescan });
	addActions ({ fa, ta });
	addActions ({ ui->action_ShowMenubar });
	addActions ({ ui->action_Scale, ui->action_ZReset });
	addActions ({ ui->action_Copy, ui->action_Paste });
	addActions ({ ui->action_RCW, ui->action_RCCW, ui->action_MH, ui->action_FV, ui->action_DSize, ui->action_HSize });
	addActions ({ ui->action_Next, ui->action_Prev, ui->action_Slideshow, ui->action_Stop });
}

MainWindow::~MainWindow ()
{
	delete ui;
}

int main (int argc, char **argv)
{
	QApplication myapp (argc, argv);

	myapp.setOrganizationName ("bernds");
	myapp.setApplicationName (PACKAGE);

	QCommandLineParser cmdp;

	cmdp.addHelpOption ();
	cmdp.addPositionalArgument ("path", QObject::tr ("Oepn <path> as a file or directory."));

	cmdp.process (myapp);

        QStringList imgdirs = QStandardPaths::standardLocations (QStandardPaths::PicturesLocation);
	if (imgdirs.isEmpty ()) {
		fprintf (stderr, "error: could not find standard Pictures directory for storing the database");
		exit (1);
	}
	QSqlDatabase::addDatabase ("QSQLITE", PACKAGE);
	auto db = QSqlDatabase::database (PACKAGE);
	db.setDatabaseName (QDir (imgdirs[0]).filePath (DB_FILENAME));
	if (db.open ()) {
		// printf ("db open success\n");
		QSqlQuery create ("create table if not exists img_tweaks (md5 string primary key, tweaks string)", db);
		QSqlQuery sync (db);
		sync.exec ("pragma synchronous=off");
	}
	QSettings settings;
	const QStringList args = cmdp.positionalArguments ();
	auto w = new MainWindow (args);
	bool domax = settings.contains("mainwin/maximized");
	if (domax)
	{
		w->showMaximized ();
	}
	else
	{
		w->show();
	}
	auto retval = myapp.exec ();
	return retval;
}
