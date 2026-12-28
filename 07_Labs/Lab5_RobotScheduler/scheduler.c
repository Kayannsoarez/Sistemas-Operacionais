#include <ctype.h>

#include "scheduler.h"

double total_usage(struct Task tasks[], int n){
  double sum = 0;

  for(int i=0;i<n;i++){
    sum = sum+(double)tasks[i].duration/tasks[i].period;
  }
  return sum;
}

// Quanto menor, mais importante
int priority_of(struct Task *task, enum Policy policy){

  if(policy==RATE_MONOTONIC){
    return task->period;
  }
  return task->deadline;
}

int is_blocked(struct Task tasks[], int i, int owner){
  return owner!=-1 && owner!=i && tasks[i].executed==tasks[i].lock_begin;
}

// Retorna a tarefa que deve usar a CPU agora, ou -1. owner é quem está com o barramento
int choose_task(struct Task tasks[], int n, enum Policy policy, int inheritance, int owner){
  int best = -1, best_priority = 0, priority;

  for(int i=0;i<n;i++){
    if(!tasks[i].active || is_blocked(tasks,i,owner)){
      continue;
    }

    priority = priority_of(&tasks[i],policy);
    if(inheritance && i==owner){
      for(int j=0;j<n;j++){
        if(tasks[j].active && is_blocked(tasks,j,owner) && priority_of(&tasks[j],policy)<priority){
          priority = priority_of(&tasks[j],policy);
        }
      }
    }

    if(best==-1 || priority<best_priority){
      best = i;
      best_priority = priority;
    }
  }

  return best;
}

// Começa a repetição seguinte, se tiver alguma esperando
void start_next(struct Task *task){

  if(task->active || task->pending==0){
    return;
  }
  task->pending--;
  task->active = 1;
  task->executed = 0;
  task->late = 0;
  task->release = task->deadline;
  task->deadline = task->deadline+task->period;
}

void simulate(struct Task tasks[], int n, enum Policy policy, int inheritance, int duration, char timeline[]){
  int owner = -1, current;
  struct Task *task;

  for(int i=0;i<n;i++){
    tasks[i].pending = 0;
    tasks[i].active = 0;
    tasks[i].deadline = tasks[i].start;
    tasks[i].completed = 0;
    tasks[i].missed = 0;
    tasks[i].worst_response = 0;
  }

  for(int now=0;now<duration;now++){

    for(int i=0;i<n;i++){
      if(now>=tasks[i].start && (now-tasks[i].start)%tasks[i].period==0){
        tasks[i].pending++;
      }
      start_next(&tasks[i]);

      // Uma repetição atrasada continua até terminar, mas só conta uma vez
      if(tasks[i].active && !tasks[i].late && now>=tasks[i].deadline){
        tasks[i].late = 1;
        tasks[i].missed++;
      }
    }

    current = choose_task(tasks,n,policy,inheritance,owner);
    if(current==-1){
      timeline[now] = '-';
      continue;
    }

    // Passa 1 ms
    task = &tasks[current];
    if(task->lock_begin!=NO_LOCK && task->executed==task->lock_begin){
      owner = current;
    }
    timeline[now] = task->letter;
    if(owner==current){
      timeline[now] = tolower((unsigned char)task->letter);
    }
    task->executed++;
    if(owner==current && task->executed==task->lock_end){
      owner = -1;
    }

    if(task->executed==task->duration){
      task->active = 0;
      task->completed++;
      if(now+1-task->release>task->worst_response){
        task->worst_response = now+1-task->release;
      }
    }
  }

  timeline[duration] = '\0';
}
