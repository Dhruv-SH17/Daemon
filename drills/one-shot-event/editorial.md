An awaiter answers three questions: must I wait (`await_ready`), what should happen once I'm paused (`await_suspend`), and what's the result (`await_resume`)?

The awaiter is a temporary in the `co_await` expression, so it lives in the coroutine's frame for as long as the wait lasts. That makes it a ready-made list node, and nothing needs to be allocated. This is an [intrusive list](/problems/intrusive-list).

**The trap is in `set`.** Resuming a coroutine ends its `co_await` expression, which destroys the awaiter. The whole frame may go too. So `a = a->next` after `resume()` reads freed memory. Read `next` first.

`set_` becomes true before anyone is resumed, so a coroutine that waits again carries straight on.

A version for several threads must add itself to the list and check the flag in one atomic step, or a `set` in between is missed.

**Say it aloud:** "Once I call `resume`, I assume the awaiter has gone."
