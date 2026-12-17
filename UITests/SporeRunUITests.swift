import XCTest

final class SporeRunUITests: XCTestCase {
    func testStoryEntry() throws {
        continueAfterFailure = false
        let app = XCUIApplication()
        app.launch()
        let story = app.buttons["STORY MODE"].firstMatch
        XCTAssertTrue(story.waitForExistence(timeout: 20))
        story.tap()
        let begin = app.buttons["Begin story"].firstMatch
        let resume = app.buttons["Continue story"].firstMatch
        let replay = app.buttons["Replay story"].firstMatch
        if begin.waitForExistence(timeout: 3) { begin.tap() }
        else if resume.exists { resume.tap() }
        else { XCTAssertTrue(replay.exists); replay.tap() }
        let chapter = app.buttons["Begin chapter"].firstMatch
        XCTAssertTrue(chapter.waitForExistence(timeout: 10))
        chapter.tap()
        XCTAssertTrue(app.buttons["Movement joystick"].waitForExistence(timeout: 20))
        XCTAssertTrue(app.buttons["Attack"].waitForExistence(timeout: 10))
        XCTAssertTrue(app.buttons["Dodge"].waitForExistence(timeout: 10))
        XCTAssertTrue(app.buttons["Interact"].waitForExistence(timeout: 10))
        XCTAssertTrue(app.buttons["Pause"].waitForExistence(timeout: 20))
    }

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
        XCTAssertTrue(app.buttons["Sonoran Sunrise"].waitForExistence(timeout: 20), app.debugDescription)
        tap("Sonoran Sunrise")
        XCTAssertTrue(app.buttons["Start run"].waitForExistence(timeout: 20), app.debugDescription)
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
