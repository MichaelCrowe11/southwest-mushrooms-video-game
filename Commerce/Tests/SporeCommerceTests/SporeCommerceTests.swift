import XCTest
@testable import SporeCommerce

final class SporeCommerceTests: XCTestCase {
    let premium = Entry(item: .premium, verified: true, revoked: false)
    let embers = Entry(item: .embers, verified: true, revoked: false)
    let scarf = Entry(item: .sunsetScarf, verified: true, revoked: false)

    func testDisabledByDefault() {
        var p = Preview()
        p.replace([premium, embers, scarf])
        XCTAssertFalse(p.access.enforce)
        XCTAssertTrue(p.access.firstChapter)
        XCTAssertFalse(Item.allCases.contains(where: p.canOffer))
    }

    func testRefundRestoreAndIndependentCosmetic() {
        var p = Preview(enabled: true)
        p.replace([premium, embers, scarf, premium])
        XCTAssertTrue(p.access.expansion)
        XCTAssertFalse(p.canOffer(.premium))
        p.failedRestore()
        XCTAssertTrue(p.restoreFailed)
        XCTAssertTrue(p.access.premium)
        p.replace([Entry(item: .premium, verified: true, revoked: true), embers, scarf])
        XCTAssertFalse(p.restoreFailed)
        XCTAssertFalse(p.access.expansion)
        XCTAssertTrue(p.access.sunsetScarf)
        XCTAssertTrue(p.canOffer(.premium))
        XCTAssertFalse(p.canOffer(.embers))
        p.replace([premium, embers, scarf])
        XCTAssertTrue(p.access.expansion)
        XCTAssertFalse(p.canOffer(.embers))
        p.replace([])
        XCTAssertFalse(p.access.premium)
        XCTAssertFalse(p.access.sunsetScarf)
        XCTAssertTrue(p.access.firstChapter)
    }

    func testUnverifiedAndPrerequisites() {
        var p = Preview(enabled: true)
        p.replace(Item.allCases.map { Entry(item: $0, verified: false, revoked: false) })
        XCTAssertFalse(p.access.premium)
        XCTAssertFalse(p.canOffer(.embers))
        XCTAssertTrue(p.canOffer(.sunsetScarf))
        p.replace([premium])
        XCTAssertTrue(p.canOffer(.embers))
    }
}
