#include "sched.h"
#include <linux/sched.h>
#include <linux/list.h>

void init_oven_rq(struct oven_rq *oven_rq)
{
	INIT_LIST_HEAD(&oven_rq->queue);
	oven_rq->oven_nr_running = 0;
}

static void enqueue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
	struct oven_rq *oven_rq = &rq->oven;
	struct sched_oven_entity *oven_se = &p->oven;

	list_add_tail(&oven_se->run_list, &oven_rq->queue);
	oven_rq->oven_nr_running++;

	pr_info("OVEN: Enqueued task %d\n", p->pid);
}

static bool dequeue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
	struct oven_rq *oven_rq = &rq->oven;
	struct sched_oven_entity *oven_se = &p->oven;

	list_del_init(&oven_se->run_list);
	oven_rq->oven_nr_running--;

	pr_info("OVEN: Dequeued task %d\n", p->pid);
	return true;
}

static struct task_struct *pick_next_task_oven(struct rq *rq, struct task_struct *prev)
{
	struct oven_rq *oven_rq = &rq->oven;

	if (list_empty(&oven_rq->queue))
		return NULL;

	struct sched_oven_entity *oven_se = list_first_entry(
		&oven_rq->queue, struct sched_oven_entity, run_list);
	struct task_struct *p = container_of(oven_se, struct task_struct, oven);

	pr_info("OVEN: Picked task %d\n", p->pid);

	return p;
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
	.task_tick			= task_tick_oven,
	.prio_changed		= prio_changed_oven,
	.update_curr		= update_curr_oven,
};