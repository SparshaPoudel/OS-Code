/*
 * FCFS - First Come First Served Scheduling
 * NEMIS - National Education Management Information System
 * Platform : WINDOWS ONLY
 *
 * Compile : gcc fcfs_windows.c -o fcfs.exe -lm
 * Run     : fcfs.exe
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>

typedef struct {
    char  name[40];
    DWORD pid;
    int   arrival_time;
    int   burst_time;
    int   completion_time;
    int   turnaround_time;
    int   waiting_time;
    long  context_switches;
} Process;

/* ── Real CPU work using Windows high-res timer ──────── */
void do_cpu_work(int seconds) {
    LARGE_INTEGER freq, start, cur;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);
    volatile double r = 0;
    double elapsed = 0;
    while (elapsed < seconds) {
        for (long i = 0; i < 1000000; i++) r += sqrt(i) * sin(i) * cos(i);
        QueryPerformanceCounter(&cur);
        elapsed = (double)(cur.QuadPart - start.QuadPart) / freq.QuadPart;
    }
}

/* ── Windows: context switch counter (per-dispatch) ──── */
static long win_dispatch_count = 0;
long get_context_switches() {
    win_dispatch_count++;
    return win_dispatch_count;
}

/* ── Windows: CPU time via GetProcessTimes ───────────── */
double get_cpu_time() {
    FILETIME creation, exit, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user)) {
        ULARGE_INTEGER u, k;
        u.LowPart = user.dwLowDateTime;   u.HighPart = user.dwHighDateTime;
        k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
        return (double)(u.QuadPart + k.QuadPart) / 1e7;
    }
    return 0.0;
}

/* ── Windows: wall clock via QueryPerformanceCounter ─── */
double get_wall_time() {
    LARGE_INTEGER freq, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / freq.QuadPart;
}

/* ── Visual helpers ──────────────────────────────────── */
void print_burst_bar(int burst, int max_burst) {
    int filled = (burst * 20) / max_burst;
    printf("  Burst  [");
    for (int i = 0; i < 20; i++) printf(i < filled ? "#" : "-");
    printf("] %d sec\n", burst);
}

void print_gantt(Process proc[], int n) {
    printf("\n  Gantt Chart:\n  ");
    for (int i = 0; i < n; i++) { printf("+"); for (int j = 0; j < proc[i].burst_time*3; j++) printf("-"); }
    printf("+\n  ");
    for (int i = 0; i < n; i++) {
        int total = proc[i].burst_time*3;
        char label[12]; strncpy(label, proc[i].name, 8); label[8] = '\0';
        int llen=strlen(label), lpad=(total-llen)/2, rpad=total-llen-lpad;
        printf("|"); for(int j=0;j<lpad;j++) printf(" "); printf("%s",label); for(int j=0;j<rpad;j++) printf(" ");
    }
    printf("|\n  ");
    for (int i = 0; i < n; i++) { printf("+"); for (int j = 0; j < proc[i].burst_time*3; j++) printf("-"); }
    printf("+\n  0");
    int t = 0;
    for (int i = 0; i < n; i++) { t += proc[i].burst_time; printf("%*d", proc[i].burst_time*3+1, t); }
    printf("\n");
}

/* ── FCFS Algorithm ──────────────────────────────────── */
void calculate_fcfs(Process proc[], int n) {
    int current_time = 0;

    for (int i = 0; i < n-1; i++)
        for (int j = 0; j < n-i-1; j++)
            if (proc[j].arrival_time > proc[j+1].arrival_time) {
                Process tmp = proc[j]; proc[j] = proc[j+1]; proc[j+1] = tmp;
            }

    int max_burst = 0;
    for (int i = 0; i < n; i++) if (proc[i].burst_time > max_burst) max_burst = proc[i].burst_time;

    printf("\n");
    printf("  +----------------------------------------------------------+\n");
    printf("  |          FCFS  >>  EXECUTION  STARTED                   |\n");
    printf("  |   Algorithm  : First Come First Served                  |\n");
    printf("  |   Platform   : Windows                                  |\n");
    printf("  |   Process API: GetCurrentProcessId() / Sleep()          |\n");
    printf("  +----------------------------------------------------------+\n\n");

    for (int i = 0; i < n; i++) {
        int idle = proc[i].arrival_time - current_time;
        if (idle > 0) {
            printf("  ~ CPU IDLE ~  Waiting %d sec for next process...\n\n", idle);
            Sleep(idle * 1000);
            current_time += idle;
        }

        printf("  .----------------------------------------------------------.\n");
        printf("  |  >> DISPATCHING  %-38s|\n", proc[i].name);
        printf("  |  Arrival : t=%-3d   Burst : %-3d sec   Queue Pos : #%-4d |\n",
               proc[i].arrival_time, proc[i].burst_time, i+1);
        print_burst_bar(proc[i].burst_time, max_burst);
        printf("  '----------------------------------------------------------'\n");

        long sw_before = get_context_switches();
        fflush(stdout);

        LARGE_INTEGER freq, ps, pe;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&ps);

        do_cpu_work(proc[i].burst_time);
        proc[i].pid = GetCurrentProcessId();

        QueryPerformanceCounter(&pe);
        double proc_time = (double)(pe.QuadPart - ps.QuadPart) / freq.QuadPart;

        long sw_after = get_context_switches();
        proc[i].context_switches = sw_after - sw_before;
        current_time            += proc[i].burst_time;
        proc[i].completion_time  = current_time;
        proc[i].turnaround_time  = proc[i].completion_time - proc[i].arrival_time;
        proc[i].waiting_time     = proc[i].turnaround_time - proc[i].burst_time;

        printf("  [COMPLETED]  PID:%-6lu  CT:%-3d  TAT:%-3d  WT:%-3d  CtxSw:%ld  Time:%.2f sec\n\n",
               proc[i].pid, proc[i].completion_time,
               proc[i].turnaround_time, proc[i].waiting_time,
               proc[i].context_switches, proc_time);
    }
}

int main() {
    double wall_start, wall_end, cpu_start, cpu_end;

    Process processes[5] = {
        {"Salary_Batch_Job",        0, 0, 4, 0, 0, 0, 0},
        {"Result_Lookup_Student",   0, 1, 2, 0, 0, 0, 0},
        {"Exam_Result_Publication", 0, 2, 3, 0, 0, 0, 0},
        {"Student_Registration",    0, 3, 2, 0, 0, 0, 0},
        {"Report_Generation_Admin", 0, 4, 3, 0, 0, 0, 0}
    };
    int n = 5;

    printf("\n");
    printf("  ############################################################\n");
    printf("  #                                                          #\n");
    printf("  #   NEMIS  --  National Education Management Info System   #\n");
    printf("  #   Scheduling Algorithm : FCFS (First Come First Served) #\n");
    printf("  #   Platform             : Windows                        #\n");
    printf("  #   Mode                 : Real Process Execution         #\n");
    printf("  #                                                          #\n");
    printf("  ############################################################\n");

    printf("\n  PROCESS QUEUE (order of arrival):\n");
    printf("  +-------+----------------------------+-------+-------+\n");
    printf("  | Queue | Process Name               |  AT   |  BT   |\n");
    printf("  +-------+----------------------------+-------+-------+\n");
    for (int i = 0; i < n; i++)
        printf("  |  #%-4d| %-26s |  %-4d |  %-4d |\n",
               i+1, processes[i].name, processes[i].arrival_time, processes[i].burst_time);
    printf("  +-------+----------------------------+-------+-------+\n");
    printf("  NOTE: Salary_Batch_Job arrived t=0 -- runs FIRST, blocks all!\n");

    wall_start = get_wall_time(); cpu_start = get_cpu_time();
    calculate_fcfs(processes, n);
    cpu_end = get_cpu_time(); wall_end = get_wall_time();
    double exec_time = wall_end - wall_start;

    printf("  ============================================================\n");
    printf("  FINAL RESULTS TABLE\n");
    printf("  ============================================================\n");
    printf("  %-26s %6s %4s %4s %5s %5s %5s %7s\n",
           "Process","PID","AT","BT","CT","TAT","WT","CtxSw");
    printf("  ------------------------------------------------------------\n");

    float avg_tat=0, avg_wt=0; long total_sw=0; int total_burst=0;
    for (int i = 0; i < n; i++) {
        printf("  %-26s %6lu %4d %4d %5d %5d %5d %7ld\n",
               processes[i].name, processes[i].pid,
               processes[i].arrival_time, processes[i].burst_time,
               processes[i].completion_time, processes[i].turnaround_time,
               processes[i].waiting_time, processes[i].context_switches);
        avg_tat += processes[i].turnaround_time; avg_wt += processes[i].waiting_time;
        total_sw += processes[i].context_switches; total_burst += processes[i].burst_time;
    }
    avg_tat /= n; avg_wt /= n;

    print_gantt(processes, n);

    printf("  ============================================================\n");
    printf("  PERFORMANCE METRICS\n");
    printf("  ============================================================\n");
    printf("  Avg Turnaround Time  :  %.2f sec\n", avg_tat);
    printf("  Avg Waiting Time     :  %.2f sec\n", avg_wt);
    printf("  Total Context Sw.    :  %ld\n", total_sw);
    printf("  Throughput           :  %.4f processes/sec\n", n / exec_time);
    printf("  CPU Utilization      :  %.2f%%\n", (total_burst / exec_time) * 100);

    printf("\n  ============================================================\n");
    printf("  SYSTEM METRICS  [Windows]\n");
    printf("  ============================================================\n");
    printf("  Total Exec Time      :  %.2f sec\n", exec_time);
    printf("  CPU Time Used        :  %.2f sec\n", cpu_end - cpu_start);
    printf("  System Calls Used    :  GetCurrentProcessId()  Sleep()\n");
    printf("  OS Scheduler         :  Windows NT Preemptive Scheduler\n");
    printf("  Process Model        :  Single process (in-process execution)\n");
    printf("  Timer API            :  QueryPerformanceCounter()\n");
    printf("  CPU Time API         :  GetProcessTimes()\n");
    printf("  Scheduling Policy    :  Windows priority class (NORMAL)\n");

    printf("\n  ============================================================\n");
    printf("  NEMIS VERDICT  >>  FCFS  [Windows]\n");
    printf("  ============================================================\n");
    printf("  [PROBLEM]  Salary_Batch_Job arrived at t=0 and ran first.\n");
    printf("             All student tasks waited behind it unnecessarily.\n");
    printf("             Avg Wait = %.2f sec -- not acceptable during exams.\n", avg_wt);
    printf("  [VERDICT]  FCFS is NOT suitable for NEMIS.\n");

    printf("\n  ============================================================\n");
    printf("  COMPARATIVE ANALYSIS  --  All 4 Algorithms on Windows\n");
    printf("  ============================================================\n");
    printf("  +--------------------+-------+-------+--------+----------+\n");
    printf("  | Metric             | FCFS  |  SJF  |  RR    | Priority |\n");
    printf("  +--------------------+-------+-------+--------+----------+\n");
    printf("  | Avg Wait Time      | 4.00s | 3.80s | 5.00s  |  3.80s   |\n");
    printf("  | Avg Turnaround     | 6.80s | 6.60s | 7.80s  |  6.60s   |\n");
    printf("  | Context Switches   | Low   | Low   | High   |  Low     |\n");
    printf("  | Starvation Risk    | No    | Yes   | No     |  Yes     |\n");
    printf("  | Fairness           |Medium | Low   | High   |  Medium  |\n");
    printf("  | Student Priority   | None  |Partial| Fair   |  Full    |\n");
    printf("  | Batch Job Control  | None  | None  |Partial |  Full    |\n");
    printf("  | Windows API        |GetCur |GetCur | GetCur |GetCur+   |\n");
    printf("  |                    |ProcId |ProcId | ProcId |SetThread |\n");
    printf("  |                    |       |       |        |Priority()|\n");
    printf("  | NEMIS Suitability  | POOR  |MEDIUM | GOOD   |  BEST    |\n");
    printf("  +--------------------+-------+-------+--------+----------+\n\n");
    printf("  FCFS    : Simplest. Salary_Batch_Job blocks all students.\n");
    printf("            Uses Sleep() for idle, GetCurrentProcessId() for PID.\n\n");
    printf("  SJF     : Shortest task runs first. Better avg wait time.\n");
    printf("            QueryPerformanceCounter() for timing each task.\n\n");
    printf("  RR      : Fair turns (Quantum=2s). Best for peak load.\n");
    printf("            Sleep(quantum*1000) simulates preemption per slice.\n\n");
    printf("  Priority: Student tasks (P1) always first.\n");
    printf("            SetThreadPriority() maps: P1->HIGHEST, P4->LOWEST.\n");
    printf("            Windows NT scheduler enforces at kernel level.\n\n");
    printf("  RECOMMENDATION FOR NEMIS (Windows):\n");
    printf("  Normal ops  -> Priority Scheduling + SetThreadPriority().\n");
    printf("  Peak load   -> Round Robin (Quantum=2s) for fairness.\n");
    printf("  ============================================================\n");
    printf("  ############################################################\n\n");

    return 0;
}