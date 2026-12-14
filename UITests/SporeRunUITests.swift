import XCTest

final class SporeRunUITests: XCTestCase {
    func testFarmAndGorge() throws {
        continueAfterFailure = false
        XCUIDevice.shared.orientation = .portrait
        let app = XCUIApplication()
        app.launch()
        func tap(_ title: String) {
            let button = app.buttons[title].firstMatch
            XCTAssertTrue(button.waitForExistence(timeout: 20), title)
            button.tap()
        }
        func capture(_ title: String) {
            let screenshot = XCTAttachment(screenshot: XCUIScreen.main.screenshot())
            screenshot.name = title
            screenshot.lifetime = .keepAlways
            add(screenshot)
        }
        tap("World map")
        XCTAssertTrue(app.buttons["Start run"].waitForExistence(timeout: 5))
        capture("World map")
        tap("Start run")
        XCTAssertTrue(app.buttons["Pause"].waitForExistence(timeout: 20))
        sleep(3)
        capture("Sonoran Sunrise")
        tap("Pause")
        tap("Title screen")
        tap("World map")
        tap("Dust Devil Gorge")
        tap("Face boss")
        XCTAssertTrue(app.buttons["Pause"].waitForExistence(timeout: 10))
        sleep(3)
        capture("Dust Devil Gorge")
        tap("Pause")
        tap("Resume")
        XCTAssertTrue(app.buttons["Pause"].waitForExistence(timeout: 5))
    }
}
