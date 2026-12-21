import SporeAccess

public enum Item: String, CaseIterable {
    case premium = "com.crowelogic.sporerun.premium"
    case sunsetScarf = "com.crowelogic.sporerun.sunsetscarf"
    case embers = "com.crowelogic.sporerun.embers"
}

struct Entry {
    let item: Item
    let verified: Bool
    let revoked: Bool
}

public struct Preview {
    private var owned = SROwnership()
    public let enabled: Bool
    public private(set) var restoreFailed = false

    init(enabled: Bool = false) { self.enabled = enabled }
    public var access: SRAccess { SREvaluate(enabled, owned) }

    mutating func replace(_ entries: [Entry]) {
        var snapshot = SROwnership()
        for entry in entries {
            entry.item.rawValue.withCString {
                SRInclude(&snapshot, $0, entry.verified, entry.revoked)
            }
        }
        owned = snapshot
        restoreFailed = false
    }

    mutating func failedRestore() { restoreFailed = true }

    func owns(_ item: Item) -> Bool {
        switch item {
        case .premium: return owned.premium
        case .sunsetScarf: return owned.scarf
        case .embers: return owned.expansion
        }
    }

    public func canOffer(_ item: Item) -> Bool {
        enabled && !owns(item) && (item != .embers || access.premium)
    }
}

#if canImport(StoreKit)
import StoreKit

@MainActor public final class SporeStore {
    public private(set) var preview = Preview()
    public init() {}

    #if DEBUG
    public enum Failure: Error { case disabled, unavailable, unverified, busy }
    public enum Outcome { case delivered, pending, cancelled, revoked, awaitingRefresh }

    private var listener: Task<Void, Never>?
    private var environment: AppStore.Environment?
    private var revision = 0
    private var busy = false

    deinit { listener?.cancel() }

    public func startTesting() async throws {
        guard !busy, !preview.enabled else { throw Failure.busy }
        busy = true
        defer { busy = false }
        guard case .verified(let app) = try await AppTransaction.shared,
              app.environment == .xcode || app.environment == .sandbox else {
            throw Failure.disabled
        }
        environment = app.environment
        preview = Preview(enabled: true)
        listener = Task { [weak self] in
            for await result in Transaction.updates {
                guard !Task.isCancelled, let self else { return }
                _ = try? await self.accept(result)
            }
        }
        await refresh()
    }

    private func acceptedItem(_ tx: Transaction) -> Item? {
        guard tx.environment == environment, tx.productType == .nonConsumable else { return nil }
        return Item(rawValue: tx.productID)
    }

    private func refresh() async {
        revision += 1
        let token = revision
        var current = [Entry]()
        for await result in Transaction.currentEntitlements {
            if case .verified(let tx) = result, let item = acceptedItem(tx) {
                current.append(Entry(item: item, verified: true, revoked: tx.revocationDate != nil))
            }
        }
        if token == revision && !Task.isCancelled { preview.replace(current) }
    }

    public func restoreAfterTap() async throws {
        guard preview.enabled else { throw Failure.disabled }
        guard !busy else { throw Failure.busy }
        busy = true
        defer { busy = false }
        do {
            try await AppStore.sync()
            await refresh()
        } catch {
            preview.failedRestore()
            throw error
        }
    }

    private func product(_ item: Item) async throws -> Product {
        guard preview.enabled else { throw Failure.disabled }
        guard let p = try await Product.products(for: [item.rawValue]).first,
              p.type == .nonConsumable, p.id == item.rawValue else { throw Failure.unavailable }
        return p
    }

    public func displayPrice(for item: Item) async throws -> String {
        try await product(item).displayPrice
    }

    public func buyAfterTap(_ item: Item) async throws -> Outcome {
        guard !busy else { throw Failure.busy }
        busy = true
        defer { busy = false }
        let p = try await product(item)
        guard preview.canOffer(item) else { throw Failure.unavailable }
        switch try await p.purchase() {
        case .pending: return .pending
        case .userCancelled: return .cancelled
        case .success(let result): return try await accept(result, expected: item)
        @unknown default: throw Failure.unavailable
        }
    }

    private func accept(_ result: VerificationResult<Transaction>, expected: Item? = nil) async throws -> Outcome {
        guard case .verified(let tx) = result, let item = acceptedItem(tx),
              expected == nil || expected == item else { throw Failure.unverified }
        await refresh()
        guard !Task.isCancelled else { throw CancellationError() }
        if tx.revocationDate != nil {
            await tx.finish()
            return .revoked
        }
        guard preview.owns(item) else { return .awaitingRefresh }
        await tx.finish()
        return .delivered
    }
    #endif
}
#endif
