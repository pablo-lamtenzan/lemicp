#include "mailbox.h"
#include "libft.h"
#include <errno.h>
#include <sys/msg.h>
#include <unistd.h>

t_mail receive_target(int msgid, int team, t_target *target) {
    t_message message;

    if (msgrcv(msgid, &message, MESSAGE_SIZE, team, IPC_NOWAIT) == -1)
        return (errno == ENOMSG ? MAIL_NOTHING : MAIL_FAILED);
    if (message.from_pid == getpid())
        return (MAIL_NOTHING);
    target->position = (t_position){.x = message.x, .y = message.y};
    target->from_pid = message.from_pid;
    return (MAIL_DONE);
}

t_mail send_target(int msgid, int team, t_position target) {
    t_message message;

    ft_bzero(&message, sizeof(message));
    message.team = team;
    message.x = target.x;
    message.y = target.y;
    message.from_pid = getpid();
    if (msgsnd(msgid, &message, MESSAGE_SIZE, IPC_NOWAIT) == -1)
        return (errno == EAGAIN ? MAIL_NOTHING : MAIL_FAILED);
    return (MAIL_DONE);
}
