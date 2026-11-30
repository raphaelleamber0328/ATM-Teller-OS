#ifndef SCHEDULER_H
#define SCHEDULER_H

/* Find the ready task with the shortest burst time */
int scheduler_select_next(void);

/* Execute ready tasks using SJF */
void scheduler_run(void);

#endif