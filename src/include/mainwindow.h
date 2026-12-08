#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <cstdio>
#include <array>

#include <QMainWindow>
#include <QGraphicsScene>
#include <QImage>
#include <QTimer>
#include <QDialog>
#include <QSettings>
#include <QSqlDatabase>
#include <QHash>

#include "imgentry.h"
#include "util-widgets.h"

// RAII wrapper around temporarily setting m_inhibit_updates in MainWindow
class bool_changer
{
	bool &m_var;
	bool m_old;

public:
	bool_changer (bool &var, bool set) : m_var (var), m_old (var)
	{
		m_var = set;
	}
	~bool_changer ()
	{
		m_var = m_old;
	}
};

class line_terminator
{
	FILE *m_f;
public:
	line_terminator (FILE *f) : m_f (f)
	{
	}
	~line_terminator() { fputc ('\n', m_f); }
};

namespace Ui
{
	class MainWindow;
};

class ClickablePixmap;
class QMovie;
class QActionGroup;
class QKeyEvent;

#include <QMutex>
#include <QSemaphore>
#include <QThreadPool>

class Renderer : public QObject
{
	Q_OBJECT
	QThreadPool m_pool;
public:

	// One big mutex around the drawing function
	QMutex mutex;

	QSemaphore completion_sem { 1 };

	std::atomic<bool> abort_render { false };

	/* Adjustment lookup tables filled by slot_render: per-channel WB/levels, then gamma,
	   each over exactly the integers 0..65535. */
	uint16_t m_aff_lut[3][65536];
	uint16_t m_gam_lut[65536];

	void do_render ();
	void slot_render (int idx, int gen, img *, img_tweaks *, int w, int h, bool);
signals:
	void signal_render_complete (int idx, int gen);
};

class MainWindow: public QMainWindow
{
	Q_OBJECT

	Ui::MainWindow *ui;

	QThread *m_render_thread {};

	QTimer m_setup_timer;
	QTimer m_resize_timer;
	QTimer m_slide_timer;
	QTimer m_db_timer;

	QSqlDatabase m_db;
	QStringList m_db_queue;

	Renderer *m_renderer;
	bool m_render_queued = false;
	struct imgq
	{
		int idx;
		bool changed;
		bool load;
		/* The space this image is destined for, in logical pixels.  Every caller says what
		   it is: the viewport for the main image, the rect it was fitted into for an extra.
		   There is no "not given" value here any more -- see size_for_image ().  */
		QSize avail;
		imgq (int i, bool c, bool l, const QSize &a)
			: idx (i), changed (c), load (l), avail (a)
		{
		}
	};
	std::vector<imgq> m_queue;

	bool m_individual_files = false;

	QImage m_qimg;

	/* Animation.  Exactly one QMovie, owned here and bound to m_idx, so that it stays on
	   the GUI thread and the render thread never sees it (img is shared with the renderer
	   under Renderer::mutex, and QMovie is not thread-safe).  m_anim_frame holds the
	   current frame already scaled to the main image's displayed size, so that
	   do_layout never has to reason about per-frame sizes - it keeps sizing from
	   m_qimg and only swaps the pixmap it hands to the view.  */
	QMovie *m_movie = nullptr;
	int m_movie_idx = -1;
	QImage m_anim_frame;
	bool m_anim_paused = false;
	bool m_animate_gifs = true;
	/* Paths known to be animated (or known not to), so that cycling back and forth
	   through a directory does not re-parse every GIF header on every switch.  */
	QHash<QString, bool> m_anim_cache;

	// We have several scaling options: unscaled, fit width, and fit window.
	// However, "unscaled" is only unscaled by default, it actually allows
	// for free scaling using D/shift-D, as in xzgv.
	double m_img_scale = 1;
	double m_free_scale = 1;

	size_t m_cur_img_size = 0;
	int m_cur_img_nlink = 0;

	QDir m_cwd;
	std::unique_ptr<QSettings> m_img_settings;
	simple_fs_model m_model;
	int m_model_gen = 0;
	int m_idx = -1;

	/* Multi-image display.  The main image is always m_idx and keeps the space it would
	   have had on its own; these are the images fitted beside it, in placement order.
	   -1 means the slot is empty.

	   m_extra_idx is computed in choose_extras (). In certain conditions, do_layout
	   may choose to override.  */
	static const int MAX_SHOWN = 10;
	static const int MAX_EXTRA = MAX_SHOWN - 1;

	std::array<int, MAX_EXTRA> m_extra_idx;
	std::array<QImage, MAX_EXTRA> m_extra_img;
	/* Where slot k was placed, in logical pixels, set by do_layout.  */
	std::array<QRect, MAX_EXTRA> m_extra_rect;

	bool m_multi_view = false;
	/* Values of the slideshow progression checkboxes. */
	bool m_rand_main = true;
	bool m_rand_extras = true;

	/* Batch layout tuning: a page is dropped when it would come out below MULTI_MIN_PCT
	   percent of the size the same image would have as the main one, unless it still holds
	   at least MULTI_NAT_PCT percent of its own on-disk width -- 100 there meaning the test
	   applies to everything and 0 never.  The gap is between two pages.  There is no setting
	   for any of them anywhere in the program, so they are simply constants here.  */
	static constexpr double MULTI_MIN_PCT = 4;
	static constexpr double MULTI_NAT_PCT = 10;
	static constexpr int MULTI_GAP = 4;

	int m_first_file_idx = -1;
	dir_entry *m_lru {};
	img_tweaks m_copied_tweaks;
	img_tweaks m_no_tweaks;

	bool m_sliding = false;
	Qt::WindowStates m_state_before_slide{};

	/* A window-state change is in flight.  The WM realises it as more than one geometry --
	   maximize to fullscreen passes through the restored size -- and laying out for that
	   intermediate frame only paints a wrongly-sized batch before the right one arrives.
	   Relayouts are held off until the state settles (see changeEvent), or m_settle_timer
	   gives up waiting in case the WM never gets there.  */
	bool m_settling = false;
	bool m_want_fullscreen = false;
	QTimer m_settle_timer;

	bool m_inhibit_updates = false;

	bool m_mouse_moving = false;
	int m_mouse_xbase = 0;
	int m_mouse_ybase = 0;

	/* Hold off relayouts across a window-state change; see perform_resizes ().  */
	void wait_for_settled (bool fullscreen);
	bool state_settled () const;

	void start_threads ();
	void restore_geometry ();

	void add_to_lru (dir_entry &);
	void prune_lru (int leave = 5);
	void clear_lru ();

	void update_model_gen ();

	void slide_elapsed ();
	void perform_resizes ();

	void zoom_in (bool = false);
	void zoom_out (bool = false);
	void scale_changed (int);

	void set_current_adjustments ();
	void update_wbcol_button (QColor);
	void update_tweaks_ui (const dir_entry &);
	void update_adjustments ();
	void do_autoblack (bool = false);
	void do_copy (bool = false);
	void do_paste (const img_tweaks &);

	void choose_wb_color (bool = false);
	void clear_wb (bool = false);
	void clear_black (bool = false);
	void clear_gamma (bool = false);
	void clear_brightness (bool = false);
	void clear_sat (bool = false);
	void clear_cspace (bool = false);

	void rotate (int adjust);
	void mirror (bool vertical);

	void enable_file_actions (bool);
	void slot_render_complete (int idx, int gen);
	void slot_save_as (bool);
	void slot_rescan (bool = false);
	void slot_rename (bool);
	void slot_delete (bool);

	void pick_wb (QMouseEvent *);
	void image_mouse_event (QMouseEvent *);
	void image_wheel_event (QWheelEvent *);

	void keyPressEvent (QKeyEvent *) override;
	void keyReleaseEvent (QKeyEvent *) override;

	void update_background ();

	void update_selection ();
	void next_image (bool);
	void prev_image (bool);
	void start_slideshow (bool);
	void stop (bool);
	void files_doubleclick ();

	void restart_render ();

	void view_controls_toggled ();
	/* Grey out what the current mode cannot use: the Tuning dock's controls while several
	   images are on screen, and the companion options when there is only one.  See its body
	   for why.  */
	void update_tweaks_available ();
	/* Choose the images to show beside the current one, and lay them out.  The only
	   place that decides this; see m_extra_idx.  */
	void choose_extras ();

	/* Directory bookkeeping over the files in the current directory.  */
	bool is_file_at (int idx) const;
	/* The next file after this one, subdirectories skipped and the end of the list wrapping
	   round to the first; with only one file that is the index itself.  */
	int next_file_after (int idx) const;
	/* Is this image already on screen, as the main one or in a slot?  */
	bool is_shown (int idx) const;
	/* Does this slot hold a page that has been laid out?  choose_extras () may claim a
	   slot that do_layout () never reached -- the batch runs out of room partway -- and
	   those have no rect.  Asking by name beats comparing against whatever a cleared
	   QRect happens to hold.  */
	bool placed_extra (int k) const;
	/* A random image from the files not already on screen, for a slideshow with
	   RandomMain; -1 when there are no others.  */
	int pick_random_main () const;
	/* Which batch slot, if any, covers this point in the image view's coordinates -- the
	   hit test behind a double click on an extra.  Returns -1 for none, including the main
	   image itself, which is already the main one.  */
	int slot_at (const QPoint &pos) const;
	void enqueue_render (int idx, bool changed, bool load, const QSize &avail);

	QString load (int idx, bool queue = true);
	void load_adjustments (dir_entry &);
	QSize size_for_image (const dir_entry &e, bool shown, const QSize &avail);
	/* What the main image is fitted into when it has no rect of its own.  */
	QSize viewport_size () const;

	/* One placement computation's output, before any member state is written: slot owners
	   after skip swaps (-1 empty), one rect per slot (empty = unplaced) and the pixmap each
	   slot keeps (null on a placed slot = render still owed).  main_rect places the main image
	   under the same framing as the slots. */
	struct extra_placement
	{
		std::array<int, MAX_EXTRA> order {};
		std::array<QRect, MAX_EXTRA> rect {};
		std::array<QImage, MAX_EXTRA> img {};
		QRect main_rect;
	};

	extra_placement place_extras (QSize vs, double dpr);
	void commit_layout (const extra_placement &p);
	bool render_settings_match (const dir_entry &entry) const;
	void do_layout ();
	void rescale_extra (int which);
	void load_config ();
	void rescale_current ();

	/* Animated GIF support.  start/stop are called from switch_to and from the two
	   places that reset m_idx to -1.  The frame is fetched by slot_movie_frame, which
	   is driven by QMovie's own timer via frameChanged - there is no second timer.  */
	void start_animation (int idx);
	void stop_animation ();
	void slot_movie_frame ();
	bool is_animated (const QString &path);
	/* The main image as it should appear right now: the current animation frame if one
	   is playing, otherwise the still poster frame.  */
	const QImage &main_image_for_layout () const { return m_anim_frame.isNull () ? m_qimg : m_anim_frame; }
	bool switch_to (int idx);

	void send_tweaks_to_db (const dir_entry &);
	void sync_to_db ();

	void discard_entries ();
	int scan_cwd (QString = QString ());
	void scan (const QString &);

	void perform_setup ();

	void prefs ();
	void help_about ();
protected:
	void closeEvent(QCloseEvent *event) override;
	void changeEvent (QEvent *) override;

public:
	MainWindow (const QStringList &);
	~MainWindow ();

signals:
	void signal_render (int idx, int gen, img *, img_tweaks *, int w, int h, bool);

};

#endif
