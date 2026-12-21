# Spore Run · StoreKit preview

This standalone Swift package has no game hooks. Leave the current game unchanged. A fresh store has preview disabled. When access.enforce is false, ignore every preview flag. Release builds omit all StoreKit operations. Only a Debug harness can opt in, and only after Apple verifies an Xcode or Sandbox app transaction. No accounts, payment requests or live products are created by setup or tests.

| Provisional non-consumable ID | Preview policy |
| --- | --- |
| com.crowelogic.sporerun.premium | Permanent full story unlock. Chapter one stays free. |
| com.crowelogic.sporerun.sunsetscarf | Optional cosmetic with no gameplay benefit. |
| com.crowelogic.sporerun.embers | Optional expansion. Offer and use require premium. Ownership survives a premium refund. |

Run `bash Commerce/check.sh` from the repository root. All systems with a C compiler exercise the actual access policy. A Mac with Xcode 15+ also runs Swift tests and builds the release configuration. The Swift tests use in-memory entries only.

## Manual acceptance in Xcode

1. Add the package to a disposable Debug app targeting iOS 16+ or macOS 13+. Select a local StoreKit configuration in its Run scheme. Create the three non-consumables above there. Keep a single SporeStore on the main actor and call startTesting() explicitly. On verification failure leave preview off.
2. Render prices with displayPrice(for:). Call buyAfterTap only from a deliberate test action for an item allowed by canOffer. Cancel and pending grant nothing. Approve pending via the transaction manager and inspect preview.access. A result of awaitingRefresh means delivery is unresolved. Do not report success.
3. Refund premium and check that the scarf remains available, the expansion becomes unavailable and the free chapter stays open. Repurchase premium and confirm expansion access returns without a second expansion purchase.
4. Call restoreAfterTap only from a Restore action. A failed sync preserves the last in-memory snapshot and sets restoreFailed. On cold start use StoreKit's current verified entitlements. A successful empty snapshot clears ownership. No writable save flags grant access. End the session by releasing the store.

This prototype has no production billing path, no UI and no durable delivery queue. Validate pending, refund, interrupted delivery, offline and restore behavior on Apple hardware before considering integration.
