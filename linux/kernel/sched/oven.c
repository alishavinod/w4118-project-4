#include "sched.h"
#include <linux/sched.h>
#include <linux/list.h>

static void init_oven_rq(struct oven_rq *oven_rq)
{
	INIT_LIST_HEAD(&oven_rq->queue);
	oven_rq->nr_running = 0;
}

static void enqueue_task_oven(struct rq *rq, struct task_struct *p, int flags) { 
    rq->oven.nr_running++; 
}

static void dequeue_task_oven(struct rq *rq, struct task_struct *p, int flags) { 
    rq->oven.nr_running--; 

}
static struct task_struct *pick_next_task_oven(struct rq *rq) { 
    return NULL; 
}

static void yield_task_oven(struct rq *rq)
{
	
}

static void task_tick_oven(struct rq *rq, struct task_struct *curr, int queued)
{

}


static void prio_changed_oven(struct rq *rq, struct task_struct *p, int oldprio)
{
	
}

static void update_curr_oven(struct rq *rq)
{

}

DEFINE_SCHED_CLASS(oven) = {
    .enqueue_task        = enqueue_task_oven,
	.dequeue_task		= dequeue_task_oven,
    .yield_task         = yield_task_oven,
	.pick_next_task		= pick_next_task_oven,
	.task_tick		= task_tick_oven,
	.prio_changed		= prio_changed_oven,
};