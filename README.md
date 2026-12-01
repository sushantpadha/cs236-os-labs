# CS 236 Operating Systems Lab (IIT Bombay, Spring 2025-26)

This repo has my lab handouts and solutions. Labs 1-3 and 9 are plain C on Linux. The rest are xv6-riscv kernel labs, and their kernel code lives as branches in a separate repo, [cs236-xv6](https://github.com/sushantpadha/cs236-xv6). Clone it into `xv6-riscv/` next to the labs:

```
git clone https://github.com/sushantpadha/cs236-os-labs.git
cd cs236-os-labs
git clone https://github.com/sushantpadha/cs236-xv6.git xv6-riscv
```

`xv6-riscv/` is in `.gitignore`, so the two repos stay separate.

## Layout

```
books/                xv6 book (2025 ed.), xv6 source listing, saved bottomupcs page on fds
lab01/  Hello OS!     handout dirs (files, memory, myos, strace, subprocess) + my answers in part1/, part2/
lab02/  processes     part1-5 solutions, report.pdf / report.txt
lab03/  pipes, signals, shell    part1-3 solutions; part3/shell.c is the mini shell
lab04/  xv6 syscalls  templates/ + lab4.patch (my solution)
lab05/  memory        template/ + lab5.patch (my solution), reports/
lab06/  process memory, shm      template/ (solution is on branch lab6)
lab07/  scheduling    template/ (solution is on branch lab7)
lab08/  threads       handout only (work is on branches lab8, lab8-orig)
lab09/  pthreads      task0-3 solutions, see note below
lab10/  futex, prod-cons, rwlock   user programs (kernel side on branch lab10)
lab11/  file system   user/ test programs (kernel side on branch lab11)
lab12/  drivers       handout (solution is on branch lab12)
labquiz4/             q1: xv6 futex patch, q2: rwlock in pthreads
diy-cfs/              extra CFS scheduler lab (handout made with Claude), tests in test/ (unfinished, branch diy-cfs-1)
scratch/              small experiments: pthread asm, signals, memory model, nasm hello
xv6-riscv/            clone of cs236-xv6 (not tracked here), one branch per lab
```

## xv6 branches

Each kernel lab is a branch off `riscv` (upstream). To see a lab's changes:

```
git -C xv6-riscv diff riscv lab7
```

The lab branches are `lab4`, `lab5`, `lab6`, `lab7`, `lab8`, `lab10`, `lab11`, `lab12` and `diy-cfs-1`. The others are:

- `riscv`: upstream xv6 plus `add_syscall.py`. Every lab branches off it.
- `lab8-orig`: the untouched lab 8 handout image. `lab8-sol` has no commits beyond `riscv`.
- `stash-lab6`, `stash-lab8-1`, `stash-lab8-2`: old stashes of unfinished attempts, saved as branches.
- `wip-sudo-chmod`: unfinished chmod and sudo syscalls with fs, sh and ls edits, branched from `lab11`.

`xv6-riscv/add_syscall.py` is a helper that wires a new syscall through `syscall.h`, `syscall.c`, `user.h` and `usys.pl`. Run it with `--dry-run` first.

## Running

The `run.sh` in each xv6 lab starts the course Docker image with `./xv6-riscv` mounted, so run it from this folder:

```
./lab07/run.sh        # then inside: make qemu
./lab07/patch.sh      # writes lab7.patch from the current xv6-riscv diff
```

The Linux labs build with the `Makefile` in each part directory.

## Notes

- `lab09/task2/` has two versions. `task2.c` uses one mutex and two condition variables. `task2_alt.c` was written two minutes later and uses a queue lock with a spinlock flag for producer state. I did not record which one I submitted.
- `labquiz4/q1/submitted.patch` is what I submitted. `full-commit.patch` is the full commit from my working repo, including test programs. The two differ in places.