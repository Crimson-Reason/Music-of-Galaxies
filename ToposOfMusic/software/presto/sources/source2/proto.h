/*
** TIMEMAP.H und UPDATE.H sollten wenn m\"oglich nicht verwendet werden,
** sondern die entsprechenden, berechneten Koordinaten!
** (Leider noch nicht besonders stark durchgezogen)
**
** $Header: /home/marcel/Atari/Presto/RPresto/RCS/proto.h,v 14.12 92/06/23 00:36:18 marcel Exp $
**
** $Log:	proto.h,v $
 * Revision 14.12  92/06/23  00:36:18  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  02:43:22  marcel
 * First revision with RCS IDs
 * 
 */

#define U unsigned
#ifndef KLUDGE_C
#define wind_update(x) my_wind_update(x)
#endif

/* DIV.S */
Aint	umuldiv(Aint a, Aint b, Aint c);
Aint	umuldivn(Aint a, Aint b, Aint c);
/* etc. */

/* INTER.S */
void	init_interrupt(void);
void	term_interrupt(void);

/* VLINE.S */
void	vline(Aint x, Aint bytes_lin);

/* GISOUND.S */
void	gi_init(void);
void	gi_play(U Aint soundlist[2], void *evenbeforeROM);

/* AKKDISP.C */
#ifdef MUSIK_H
void	ad_show(POLYGON polygon[], Aint anz);
#endif

/* BLOCK.C */
void	check_all(void);
void	blk2_check(void);
void	blk_show(Aint bild, Aint time, Aint anf, Aint end);
void	blk2_draw(Aint time, Aint anf, Aint end);
void	blk_start(Aint time, Aint anf);
void	blk_end(Aint time, Aint end);
void	blk_hide(Aint time);
void	blk_ltmap(Aint time);
void	blk2_ltmap(Aint time, Aint setto);
void	blk_dtmap(Aint time);
void	blk2_ttmap(Aint time, double faktor);
void	blk_ttmap(Aint time);
void	blk_chtmap(Aint a, Aint e, Aint wert);
void	blk_transpo(Aint time);
void	blk_umkehr(Aint time);
void	blk_remap(Aint time, Aint a, Aint e, Aint sound);
void	blk_delete(Aint time);
void	blk_erase(Aint time);
void	blk_krebs(Aint time);
void	blk_merge(Aint time, Aint where);
Aint	blk_copy(Aint time, Aint where);
void	blk_move(Aint time, Aint where);
void	blk_ptdel(Aint anf, Aint end);
#ifdef MUSIK_H
Aint	check_reg(NOTE_EVENT *pos, char *comment);
#endif

/* CONTDATA.C */
#ifdef BOOL_DEFINED
bool	cd_stom_contdata(Aint a, Aint e, Aint t_offset);
bool	cd_popup_major(bool draw_scale);
bool	cd_popup_minor(void);
bool	cd_click(Aint x, Aint y, Aint but);
void	cd_delete(Aint a, Aint e, Aint index, bool adjust);
void	cd_delete_mami(Aint a, Aint e, Aint major, Aint minor, bool adjust);
#ifdef __STDIO
bool	cd_store(FILE *fp_out, Aint a, Aint e);
bool	cd_load(FILE *fp_in, long length, long refnum, Aint offset, Aint end);
#endif
#endif
void	cd_init(void);
void	cd_update(Aint bild, Aint major, Aint minor, Aint time);
void	cd_popup_init(void);
void	cd_on(void);
void	cd_off(void);
Aint	cd_uny(Aint y);

/* DIALOG.C */
#if 0 /* Ist in tss_lib */
void	form_xdial(Aint mode, Aint x, Aint y, Aint w, Aint h);
#endif
#ifdef __AES__
void	form_xcenter(OBJECT *tree, Aint *x, Aint *y, Aint *w, Aint *h);
Aint	do_xdialog(OBJECT *tree, Aint saveindex, Aint (*touchfunc)(Aint));
Aint	formular(OBJECT *form);
#endif

/* DRUMMAP.C */
void	dm_init(void);
void	dm_edit(U char chan, U char prog);
void	dm_editchange(Aint button);
U char	dm_stom_hoehe(U char chan, U char prog, U char hoehe);
char *	dm_inst(U char chan, U char prog, U char hoehe);
#ifdef BOOL_DEFINED
bool	dm_dm(U char chan, U char prog);
#ifdef __STDIO
bool	dm_store(FILE *fp_out, Aint a, Aint e);
bool	dm_load(FILE *fp_in, long count, long refnum, Aint offset, Aint endtime);
#endif
#endif

/* EZORNA.C */
void	clear_oper(void);
#ifdef BOOL_DEFINED
bool	easy_ornament(Aint obj);
#endif

/* GRAPHINP.C */
Aint	frage_reset(void);
Aint	score_time(void);
Aint	mouse_time(Aint mx);
Aint	scale_time(void);
Aint	set_slider(Aint time);
void	blk_menu(Aint enable);
void	work_menu(Aint enable);
void	metro_menu(void);
void	blk_graphinp(Aint enable);
char *	b_def_name(Aint obj);
void	move_score(Aint von, Aint nach, Aint time);
void	s_play(Aint obj, Aint offobj);
Aint	b_check(Aint obj, Aint shift);
void	set_score_name(const char *name);
Aint	graphik_input(void);

/* HANDLE.C */
Aint	hndl_key(Aint event, Aint *key, Aint msg[8]);
void	hndl_menu(Aint title, Aint entry);

/* IMGDEC.C */
#ifdef __STDIO
Aint	convertIMGToTIFF(FILE *stream, U char *tiffData);#endif

/* KEYINPUT.C */
Aint	key_input(void);
Aint	key_ende(Aint init);
void	dyn_numslide(void);
void	dyn_slidenum(void);
#ifdef __AES__
void	radio_select(OBJECT *tree, Aint obj, Aint flag, Aint show);
void	blink(OBJECT *tree, Aint obj);
void	do_slider(OBJECT *tree, Aint child, Aint parent);
void	objc_xywh(OBJECT *tree, Aint obj, GRECT *extents);
#endif

/* KICONS.C */
#ifdef BOOL_DEFINED
bool	ki_init(char *name);
void	km_setkoord(bool up);
#endif
#ifdef KMN_H
void	ki_draw(INDICES idx, Aint x, Aint y);
#endif
void	ki_takt(Aint x, Aint y);
void	ki_whole_system(Aint x, Aint y, Aint w);
void	ki_auxline(Aint x, Aint y, Aint w, Aint count);
void	ki_text(Aint x, Aint y, char *s, Aint *newx);

/* KLUDGE.C */
Aint	my_wind_update(Aint begend);
void	my_wind_reset(void);
#ifdef FREE
void	my_free(void *ptr);
void	*my_malloc(size_t size);
void	my_malloced(void *ptr);
#endif

/* KMN.C */
#ifdef __AES__
void	km_set_popup(OBJECT *tree, Aint obj);
Aint	km_popup(OBJECT *tree, Aint obj);
#endif
#ifdef MUSIK_H
#ifdef BOOL_DEFINED
Aint	km_do_show(NOTE_EVENT *noe_beg, Aint a, Aint e, Aint offset, Aint *lastxsuccess, bool resume);
#endif
#endif
void	km_show(void);
void	km_rescale(void);
#ifdef KMN_H
void	km_taktinfo(Aint time, TAKTPOS *tp);
void	km_nexttakt(const TAKTPOS *tp, TAKTPOS *next);
#endif

/* KPRINT.C */
#ifdef __VDI__
#ifdef BOOL_DEFINED
void	kp_cpyfm(Aint pxy[8], const MFDB *mfdb, bool rotate);
#endif
#endif
void	kp_text(Aint x, Aint y, char *s, Aint *newx);
void	kp_line(Aint pxy[4]);
void	kp_print(void);

/* MAIN.C */
void	term(void);
#ifdef BOOL_DEFINED
bool	init(void);
#endif
Aint	wind_topped(Aint event);
void	save_desk(void);
void	cls(Aint x, Aint y, Aint w, Aint h);
void	main(void);
#ifdef __VDI__
void	xcls(Aint x, Aint y, Aint w, Aint h, MFDB *pdst);
#endif
#ifdef __AES__
Aint	editone(OBJECT *tree, Aint obj);
Aint	editone2(OBJECT *tree, Aint obj);
Aint cdecl desk_redraw(PARMBLK *parmblk);
#endif

/* MCONV.C */
U char	mtos_hoehe(U char hoehe);
U char	mtos_laut(U char laut);
U char	mtos_sound(U char channel); /* ACHTUNG! Benutzt GLOB score.pee_pos! */
Aint	mtos_key(Aint timemap, Aint kbd);
U char	stom_hoehe(U char hoehe);
U char	stom_laut(U char laut);
U char	stom_sound(U char sound);
Aint	stom_takt(Aint time, Aint lasttime, Aint timemap, Aint algorithm);
Aint	stom_curstime(Aint scale, Aint a, Aint e);
#ifdef MUSIK_H
bool	stom_noe_queue(PERF_EVENT *pee_beg, NOTE_EVENT *noe_beg, U Aint lasttime, U Aint t_offset, Aint timemap);
#endif

/* MENUKEYS.C */
void	key_init(void);
char	key_upper(char c);
Aint	key_search(char *key, Aint retval);
Aint	key_code(U Aint keycode);

/* MFILE.C */
void	force_ext(char *name, char *newext);
Aint	load(Aint pos);
Aint	load_score(char *filename, char *msg, Aint pos);
void	store(Aint a, Aint e);
Aint	store_score(char *filename, char *msg, Aint ask, Aint a, Aint e);
void	delete(void);
Aint	del_file(char *filename, char *msg);

/* MIDIFILE.C */
void	writevarlen(U long value);
U long	readvarlen(void);
long	findchunk(long name, long *size, long fsize, long nextchunk);
Aint	load_midi(char fname[], char msg[], Aint pos);
Aint	store_midi(char fname[], char msg[], Aint new, Aint a, Aint e);
Aint	loadmidi(Aint pos);		/* | Dies sind die global	*/
void	storemidi(Aint a, Aint e);	/* | definierten Funktionen.*/
Aint	readnotes(double timebase, long offset);
#ifdef __STDIO
U Aint	get2(FILE *file);
U long	get3(FILE *file);
U long	get4(FILE *file);
#endif

/* MINIT.C */
Aint	init_score(void);
Aint	reinit_score(void);
Aint	term_score(void);
void	init_oper(void);
void	init_regs(void);
void	term_record(void);
void	init_midi(void);
Aint	init_keyb(void);
Aint	init_musik(void);
Aint	term_musik(void);
#ifdef MUSIK_H
void	term_noe(NOTE_EVENT *noe_pos);
#endif

/* MKEYB.C */
char	get_midi(void);
void	clear_inprogress(void);
void	clear_midi(void);
void	reset_curspos(void);
Aint	record(Aint cue, Aint rec);
#ifdef MUSIK_H
void	o_oneplay(NOTE_EVENT *noe_pos);
long	scan_tri(REC_EVENT *mid_ev, long message);
void	play(PLAY_EVENT *mie_beg, bool smpte);
#endif

/* MOPER.C */
Aint	mod_71(Aint x);
Aint	set_matrix(Aint flag, Aint invert, Aint t0, Aint t1, Aint art, long nr);
Aint	o_test(Aint achsenx, Aint achseny, Aint x, Aint y);
#ifdef MUSIK_H
void	o_getpunkt(Aint achsenx, Aint achseny, NOTE_EVENT *noe_pos, VEKTOR *p);
void	o_putpunkt(Aint achsenx, Aint achseny, NOTE_EVENT *noe_pos, VEKTOR *p);
void	sort_reg(REG *reg);
Aint	inside(Aint x, Aint y, POLYGON p[], Aint anz);
void	transform(VEKTOR *y);
Aint	o_trans(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[], Aint reverse);
Aint	o_play(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[], Aint reverse);
Aint	o_faerb(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[], Aint reverse, Aint womit, Aint wert);
Aint	o_edit(Aint achsenx, Aint achseny, Aint x, Aint y, Aint sound, Aint setzen);
Aint	o_move(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[], Aint reverse, Aint x, Aint y);
Aint	o_copy(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[], Aint reverse, Aint x, Aint y);
void	o_scroll(Aint count, Aint dir);
#endif

/* MORNA.C */
Aint	load_motiv(U Aint time, U Aint anfang, U Aint ende);
void	bit_set(U Aint x, U Aint y, U char *bitfeld, U Aint anfang, U Aint ende);
Aint	bit_test(U Aint x, U Aint y, U char *bitfeld, U Aint anfang, U Aint ende);
void	alteration(U char *bitfeld, Aint modus, Aint *x, Aint *y, U Aint anfang, U Aint ende, Aint prozent, Aint schiene);
Aint	ornament(Aint modus, U Aint anfang, U Aint ende, Aint schiene);
Aint	promille_ornament(Aint modus, unsigned Aint a, unsigned Aint e, Aint schiene, Aint promfrom, Aint promto);

/* MPERF.C */
Aint	stom_perf(Aint bild, U Aint time, Aint timemap);
Aint	p_copy(U Aint time);
Aint	p_insert(U Aint time);
Aint	p_update(U Aint time);
#ifdef MUSIK_H
PERF_EVENT *p_duplicate(U Aint time);
#endif

/* MPOPUP.C */
char *	o_get3popupstr(void);
char *	o_get6popupstr(void);
#if defined(__AES__) && defined(BOOL_DEFINED)
bool	o_3popup(OBJECT *tree, Aint obj, OBJECT *other_tree, Aint other_obj);
bool	o_6popup(OBJECT *tree, Aint obj, OBJECT *other_tree, Aint other_obj);
void	o_3popup_nopopup(OBJECT *tree, Aint obj, OBJECT *other_tree, Aint other_obj, Aint popret);
#endif

/* MREG.C */
Aint	b_play(Aint bild, U Aint time, U Aint ende, Aint timemap, Aint tempo);
Aint	b_record(Aint score, Aint buffer, U Aint time, Aint tempo);
Aint	b_move(Aint von, Aint nach, Aint opcode, U Aint time);
U Aint	reg_time(Aint bild);

/* MSCOR.C */
void	key_take(void);
void	key_delete(void);
#ifdef MUSIK_H
void	del_noe(NOTE_EVENT **beg, NOTE_EVENT *obj);
NOTE_EVENT *crea_noe(void);
NOTE_EVENT *copy_noe(NOTE_EVENT *original);
Aint	same_noe(NOTE_EVENT *a, NOTE_EVENT *b);
Aint	same_noe_4d(NOTE_EVENT *a, NOTE_EVENT *b);
void	merge_score(REG *reg);
Aint	akku_reg(REG *reg1, REG *reg2, Aint opcode);
Aint	load_reg(REG *reg, U Aint time);
Aint	back_reg(REG *reg, U Aint time);
#endif

/* MTIME.C */
void	nomem(void);
Aint	lin2log(Aint bild, double tempo);
Aint	lin3log(double tempo);
void	reset_timer(void);
U long	get_time(void);
U long	vbclock(void);
void	clear_mt(U Aint von, U Aint bis);
void	t_garcol(void);
#ifdef BOOL_DEFINED
bool	set_timemap(bool timemap, U Aint t0);
bool	set_nullpunkt(bool timemap, U Aint t0);
bool	recalc_timemap(bool timemap);
#endif
Aint	t_edit(U Aint t_alt, U Aint t_neu, U Aint tempo);
Aint	t_insert(U Aint time, Aint count);
U long	stom_time(U Aint time, Aint timemap);
U Aint	mtos_time(U long time, Aint timemap);
U Aint	get_tempo(U Aint time);
#ifdef MUSIK_H
U Aint	t_test(U Aint t_window, U Aint t_offset, TWOPOINTS *env);
#endif

/* MTRAFO.C */
void	trafo_dial(void);
void	set_trafo(Aint t);
void	set_kombi(Aint k);
void	save_trafo(void);
void	load_trafo(void);
#ifdef MUSIK_H
void	mulmat(VEKTOR *dv, MATRIX *dm, VEKTOR *sv, MATRIX *sm);
#ifdef BOOL_DEFINED
bool	invmat(VEKTOR *vektor, MATRIX *matrix);
#endif
#endif
#ifdef __AES__
Aint	trafo_popup(OBJECT *tree, Aint obj, Aint skip, Aint offset);
Aint	update_trafo_popup(OBJECT *, Aint, Aint, Aint, OBJECT *other_tree, Aint other_obj);
#endif

/* MULTIT.C */
#ifdef BOOL_DEFINED
bool	mt_may_split(Aint a, Aint e);
bool	mt_may_join(void);
U long	mt_stom_time(U Aint time, bool timemap, Aint icon);
bool	mt_switch_map(Aint key);
bool	mt_do_split(Aint a, Aint e, char *name);
#ifdef __STDIO
bool	mt_store(FILE *fp_out, Aint a, Aint e);
bool	mt_load(FILE *fp_in, long length, long refnum, Aint offset, Aint endtime);
#endif
#endif
void	mt_recalc_all(Aint a, Aint e);
void	mt_split(void);
void	mt_show_active(Aint time);
void	mt_check_active(void);
void	mt_join(Aint time);
void	mt_split_at(Aint time);
void	mt_hierarchy(Aint time);
Aint	mt_update(Aint bild, Aint time);
void	mt_rsc_init(void);
void	mt_reenable_nodraw(void);
void	mt_reenable(void);
void	mt_show_name(void);
void	mt_set_name(void);
void	mt_move(Aint a, Aint e, Aint time);
void	mt_remove(Aint a, Aint e);
void	mt_dehn(Aint a, Aint e, Aint faktor, Aint delta);
void	mt_stauch(Aint a, Aint e, Aint faktor, Aint delta);
#ifdef MUSIK_H
void	mt_init(SUBT_EVENT *st);
Aint	mt_may_move(SUBT_EVENT *st, Aint time);
U Aint	mt_test(SUBT_EVENT *st, U Aint t_window, U Aint t_offset, TWOPOINTS *env);
Aint	mt_recalc(SUBT_EVENT *st, Aint from, Aint to);
void	mt_clear_subtmap(SUBT_EVENT *st);
Aint	mt_get_tempo(SUBT_EVENT *st, Aint time);
Aint	mt_edit(SUBT_EVENT *st, U Aint t_alt, U Aint t_neu, U Aint tempo);
#ifdef BOOL_DEFINED
bool	mt_find_curve(U Aint t0, U Aint x, U Aint y, TWOPOINTS *env);
bool	mt_check_st(SUBT_EVENT *st, SUBT_EVENT *parent, Aint a, Aint e);
#endif
#endif

/* MVISU.C */
Aint	b_update(Aint bild, Aint time);
Aint	o_update(Aint achsenx, Aint achseny);

/* OMULTI.C */
#ifdef BOOL_DEFINED
void	set_scale(bool kbd);
#endif
#ifdef MUSIK_H
void	move_motiv(REG *from, REG *to);
Aint	copy_motiv(REG *from, REG *to);
void	swap_motiv(REG *from, REG *to);
#ifdef BOOL_DEFINED
bool	motiv_is_local(REG *reg);
#endif
#endif
#ifdef __AES__
void	set_note_popup(OBJECT *tree, Aint obj);
void	set_tonart_popup(OBJECT *tree, Aint obj);
void	set_prozent_edit(OBJECT *tree, Aint obj);
void	set_takt_edit(OBJECT *tree, Aint obj);
#ifdef BOOL_DEFINED
bool	put_motiv_popup(OBJECT *tree, Aint obj, Aint idefix, Aint a, Aint e);
bool	put_netz_popup(OBJECT *tree, Aint obj, Aint idefix);
bool	get_motiv_popup(OBJECT *tree, Aint obj, Aint idefix);
bool	get_netz_popup(OBJECT *tree, Aint obj, Aint idefix);
bool	get_note_popup(OBJECT *tree, Aint obj, Aint idefix);
bool	get_tonart_popup(OBJECT *tree, Aint obj, Aint idefix);
bool	get_prozent_edit(OBJECT *tree, Aint obj);
bool	get_takt_edit(OBJECT *tree, Aint obj);
#endif
#endif
void	put_motiv(Aint dest);
void	get_motiv(Aint source);
void	put_netz(Aint dest);
void	get_netz(Aint source);
void	edit_motiv_names(void);
void	load_orna(void);
void	save_orna(void);
void	key_mask(void);
void	update_range(void);

/* OPERSCO.C */
void	o_redraw(void);
void	init_pixel(void);
void	p_line(Aint x);
void	o_xcross(Aint x);
void	o_ycross(Aint y);
void	o_cross(Aint x, Aint y);
void	o_move_cross(Aint x, Aint y, Aint *oldx, Aint *oldy);
void	o_delete(void);
void	o_pixel(Aint x, Aint y, Aint sound, Aint farbe);
Aint	oper_mouse(Aint *x, Aint *y, Aint *gedrueckt, Aint faerben);
void	set_wert(Aint mode, Aint val);
Aint	get_wert(Aint mode);
Aint	o_get_mode(Aint obj);
void	o_search(void);
Aint	o_select(Aint mode);
Aint	o_change(Aint mode, Aint sel_obj, Aint state);
void	o_instdial(Aint mode, Aint sel_obj, Aint state);
Aint	o_achse2obj(Aint achse);
void	perf_update(Aint mode);
void	set_default(void);
void	o_chfaerbto(Aint state);
Aint	call_ot(Aint mode);
Aint	o_menu(Aint obj, Aint retval);
Aint	oper_sco(Aint obj);
Aint	o_inst2snd(Aint instrum);
Aint	k_inst2snd(Aint instrum);
Aint	b_inst2snd(Aint instrum);
void	o_pianola(Aint x, Aint y, Aint balken, Aint paint);
void	o_paint(Aint *x, Aint *y, Aint *gedrueckt, Aint *oldx, Aint *oldy);
#ifdef MUSIK_H
void	set_note_wert(NOTE_EVENT *pos, Aint mode, Aint val);
Aint	get_note_wert(NOTE_EVENT *pos, Aint mode);
#endif

/* ORNA.C */
void	fill_orna(Aint x1, Aint y1, Aint x2, Aint y2, Aint x3, Aint y3);
void	update_orna(void);
Aint	ornamator(void);
void	set4(char *s, Aint val);

/* POPUP.C */
#ifdef __AES__
Aint	popup(/*const*/ OBJECT *ptree, Aint pobj, /*const*/ char **str, Aint defval);
#ifdef	BOOL_DEFINED
bool	rc_intersect(const GRECT *r1, GRECT *r2);
#endif
#endif

/* PROTECT1.C */
void	get_protector_info(char name[37]);

/* PROTECT2.C */
void	show_protector_info(void);

/* PROTECT3.C */
#ifdef BOOL_DEFINED
bool	password(char *serial, char *name, char *location, char *password);
bool	login(void);
#endif
void	identify(void);

/* PROTECT4.C */
void	checklicense(void);

/* SLIDSPRI.C */
void	l_init(void);
void	big_pixel(Aint x, Aint y);
void	b_line(Aint mode, Aint x1, Aint y1, Aint x2, Aint y2);
void	b_delete(Aint bild);
void	pixel(Aint bild, Aint einsatz, Aint hoehe);
void	save_sprite(Aint mode, Aint x, Aint y, Aint w, Aint h);
void	show_sprite(Aint mode, Aint x, Aint y, Aint w, Aint h);
void	line(Aint mode, Aint x, Aint y);
void	save_line(Aint mode, Aint x, Aint y);
void	show_line(Aint mode);
void	show_time(Aint mode, Aint x);
void	slidebox(Aint mode, Aint *sp_x);
#ifdef __AES__
Aint	drag(OBJECT *tree, Aint obj);
#endif
#ifdef BOOL_DEFINED
void	show_realt(U Aint time, bool draw);
#endif

/* SMPTE.C */
void	smpte_reset_timer(void);
void	smpte_reset_state(void);
signed long smpte_get_time(void);
void	smpte_dialog(void);

/* TAKT.C */
void	orchester(void);
Aint	set_metronom(Aint time);
Aint	calc_takt(Aint x);
#ifdef MUSIK_H
Aint	clear_metronom(TAKT_EVENT *tae_akt);
TAKT_EVENT *get_takt(Aint time);
#endif

/* TEXT.C */
void	tx_init(void);
void	tx_rsc_init(void);
Aint	tx_vertpos(Aint bild, Aint index);
Aint	tx_index(Aint y);
void	tx_update(Aint bild, Aint time);
#ifdef BOOL_DEFINED
bool	tx_click(Aint x, Aint y, Aint but);
#ifdef __STDIO
bool	tx_store(FILE *fp_out, Aint a, Aint e);
bool	tx_load(FILE *fp_in, long length, long refnum, Aint offset, Aint end);
#endif
#endif

/* TIMEMAP.C */
U char	maus_status(void);
void	left_release(void);
void	both_release(void);
void	tmap_edit(void);
void	t_xcross(Aint x);
void	t_ycross(Aint y);
void	t_cross(Aint x, Aint y);
void	t_move_cross(Aint x, Aint y, Aint *oldx, Aint *oldy);
void	pline(Aint x1, Aint x2, Aint x3, Aint x4);

/* TRAFO.C */
void	t_select(Aint obj);
void	t_deselect(Aint obj);
void	setstr(Aint obj, char *str);
void	set_help(Aint tra_flag);
void	fill_trafo(Aint x1, Aint y1, Aint x2, Aint y2, Aint x3, Aint y3);
void	update_matrix(Aint full);
void	set_spiegel(Aint obj);
void	set_drehung(Aint obj);
void	set_scherung(Aint obj);
void	set_streckung(Aint obj);
void	set_achs(Aint obj);
Aint	trafomator(void);

/* UNDO.C */
void	kill_undo(void);
void	save4undo(Aint reg);
#ifdef BOOL_DEFINED
bool	oper_undo(void);
bool	glob_undo(void);
#endif

#undef U

