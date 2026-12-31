/* Recomp Achievements (RecompLauncher). See kss_achievements.c. */
#ifndef KSS_ACHIEVEMENTS_H
#define KSS_ACHIEVEMENTS_H
void KssAchStart(void);        /* the game itself starts (not the menu, not the setup) */
void KssAchFrame(void);        /* after every game frame */
void KssAchStateLoaded(void);  /* a save state or rewind changed the game's memory */
void KssAchStop(void);
#endif
