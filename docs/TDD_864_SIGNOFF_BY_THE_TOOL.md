# TDD 864: the sign-off commit made by the tool

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-23)

Stage 863's branch said "signed off by the inbox (request 477)" 8 s after 477 was rejected. `make ask-wait` was right: it
printed "rejected" and exited non-zero. The session's command was `make ask-wait ID=477 | tail -2 && git commit ... && git
push`: the shell took `tail`'s exit code. `make land` looked 477 up and refused, so nothing landed.

Every sign-off commit by the inbox since 2026-12-19 was held against its request (218): 863's alone was made on a rejection.
752's request 294 was signed provisionally first and rejected by the user after.

A second gap: `make land` took "signed off by the user" on its words alone. Stage 679's names request 330, which the user
rejected with a follow-up. Every queued branch's names a signed request (665, 683, 733, 766), so none is refused by this.

| Phase | What | Test |
|---|---|---|
| 1 | `make ask-wait COMMIT=1` (`commit_signoff`): the commit made only where the request is signed (or provisionally), on its own branch, with nothing staged, once | inbox_self_test: signed, rejected, provisional, another branch, something staged, asked twice, and 863's own pipe |
| 2 | `make land` (`signed_off`): the user's sign-off names its request, looked up as the inbox's is; the refusal says how to record it | land_self_test |
