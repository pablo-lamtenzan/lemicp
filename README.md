# lem-ipc

Teams of players fight on a shared board. Each player is a process; they share the board through System V IPC.

## Run

```sh
make                 # ./lemipc
make bonus           # also ./lemipc_display

./lemipc 1 &         # team 1
./lemipc 2 &         # team 2
./lemipc 2           # team 2
./lemipc_display     # watch the game (another terminal, may start first)
```

- `./lemipc <team> [level]`: team is 1 to 999999999; level is `0` wanderer, `1` lone hunter, `2` squad (default).
- Each player prints the board on stdout and one `key=value` event per line on stderr.
- Ctrl+C on any player stops the whole game and frees the IPCs.
- Other board size: `make bonus BOARD_WIDTH=20 BOARD_HEIGHT=15` (1 to 100 each, default 10).
- After a `kill -9`, remove leftovers with `ipcrm -M 0x4c454d49 -S 0x4c454d49 -Q 0x4c454d49`.

## How it works

```mermaid
flowchart LR
    P1["./lemipc 1"] & P2["./lemipc 2"] & P3["./lemipc 2"] --> SEM["semaphore<br/>one player at a time"]
    P1 & P2 & P3 --> MSG["message queue<br/>one target per team"]
    P1 & P2 & P3 --> SHM["shared memory<br/>board, stopping flag,<br/>counters, kills per team"]
    D["./lemipc_display"] -. read-only .-> SHM
```

```mermaid
flowchart TD
    join --> lock
    lock --> stopping{stopping?}
    stopping -- yes --> leave
    stopping -- no --> surrounded{surrounded?}
    surrounded -- yes --> die --> leave
    surrounded -- no --> read["read team target"] --> move["move one tile"] --> send["send team target"]
    send --> unlock --> print["print board"] --> sleep --> lock
    leave --> clear["clear my tile"] --> empty{board empty?}
    empty -- yes --> remove["remove all IPCs"]
    empty -- no --> exit["unlock and exit"]
```

## Logic

- **Start.** The first player wins `semget(IPC_CREAT | IPC_EXCL)`, creates the shared memory and the queue, and its first `lock` publishes the game. Others wait until the semaphore has been used once, then join.
- **One turn per lock.** Everything shared is read and written between `lock` and `unlock`; printing and sleeping happen outside.
- **Placement.** A new player takes the empty tile farthest from every player.
- **Death.** A player touched (8 neighbours) by 2 players of the same enemy team leaves the board.
- **Strategy.** Target the enemy my team sent, else the nearest one; step towards the nearest free tile around it; stay once touching it. Ties follow reading order and the direction table (up, right, down, left).
- **Messages.** `mtype` is the team: each player takes the team's pending target and sends its own, so at most one waits per team. A player ignores its own messages.
- **End.** When a death leaves one team, it wins and the game stops. Ctrl+C, SIGTERM or SIGHUP also stop it. Each player leaves on its next turn; the one that leaves the board empty removes the IPCs.

| File | Role |
|---|---|
| `main.c` | arguments, start |
| `process.c` | signals, output buffers |
| `ipc.c` | create, join, lock, remove IPCs |
| `board.c` | board rules: placement, death, teams left |
| `strategy.c` | target, step, wander |
| `mailbox.c` | team messages |
| `player.c` | join, turn, leave |
| `score.c` | kills per team |
| `report.c` | board and events output |
| `display.c` | read-only display client |

Known limits: 1 vs 1, teams of one or only wanderers never end (Ctrl+C does); a player suspended with Ctrl+Z while holding the lock freezes the others; `kill -9` leaves a ghost tile.
