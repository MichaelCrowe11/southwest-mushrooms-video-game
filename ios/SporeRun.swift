import SwiftUI
import WebKit
import UIKit
import AVFoundation

@main
struct SporeRunApp: App {
    var body: some Scene {
        WindowGroup {
            GameView()
                .ignoresSafeArea()
                .statusBarHidden(true)
                .persistentSystemOverlays(.hidden)
        }
    }
}

struct GameView: UIViewRepresentable {
    @Environment(\.scenePhase) private var phase

    func makeCoordinator() -> Bridge { Bridge() }

    func makeUIView(context: Context) -> WKWebView {
        // Explicit game audio policy: respect the game's mute switch and mix with other apps.
        context.coordinator.prepareAudio()
        let configuration = WKWebViewConfiguration()
        configuration.allowsInlineMediaPlayback = true
        configuration.mediaTypesRequiringUserActionForPlayback = []
        configuration.userContentController.add(context.coordinator, name: "impact")
        configuration.userContentController.add(context.coordinator, name: "gameAudio")
        let view = WKWebView(frame: .zero, configuration: configuration)
        view.navigationDelegate = context.coordinator
        view.scrollView.contentInsetAdjustmentBehavior = .never
        view.scrollView.bounces = false
        view.isOpaque = false
        view.backgroundColor = UIColor(red: 0.03, green: 0.18, blue: 0.21, alpha: 1)
        context.coordinator.loadGame(in: view)
        return view
    }

    func updateUIView(_ view: WKWebView, context: Context) {
        if phase != .active {
            context.coordinator.audio.setForeground(false)
            view.evaluateJavaScript("if (typeof pause === 'function') pause()",
                                    completionHandler: nil)
        } else {
            context.coordinator.audio.setForeground(true)
        }
    }

    static func dismantleUIView(_ view: WKWebView, coordinator: Bridge) {
        view.configuration.userContentController.removeScriptMessageHandler(forName: "impact")
        view.configuration.userContentController.removeScriptMessageHandler(forName: "gameAudio")
        coordinator.audio.setForeground(false)
        view.navigationDelegate = nil
    }

    @MainActor
    final class Bridge: NSObject, WKNavigationDelegate, WKScriptMessageHandler {
        private let game = Bundle.main.url(forResource: "index", withExtension: "html",
                                           subdirectory: "dist")
        let audio = GameAudio()
        private let pick = UISelectionFeedbackGenerator()
        private let jump = UIImpactFeedbackGenerator(style: .soft)
        private let hit = UIImpactFeedbackGenerator(style: .rigid)
        private let finish = UINotificationFeedbackGenerator()

        func prepareAudio() { audio.prepare() }

        func loadGame(in view: WKWebView) {
            guard let game else {
                view.loadHTMLString("<h1>Game files missing. Please reinstall Spore Run.</h1>", baseURL: nil)
                return
            }
            view.loadFileURL(game, allowingReadAccessTo: game.deletingLastPathComponent())
        }

        func webViewWebContentProcessDidTerminate(_ webView: WKWebView) {
            loadGame(in: webView)
        }

        func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction,
                     decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
            guard let url = action.request.url else { decisionHandler(.cancel); return }
            if url.isFileURL, let game,
               url.deletingLastPathComponent().standardizedFileURL == game.deletingLastPathComponent().standardizedFileURL,
               ["index.html", "privacy.html"].contains(url.lastPathComponent) {
                decisionHandler(.allow)
                return
            }
            if game == nil && url.absoluteString == "about:blank" { decisionHandler(.allow); return }
            decisionHandler(.cancel)
            guard action.navigationType == .linkActivated else { return }
            if (url.scheme == "https" && url.host == "www.youtube.com") ||
               (url.scheme == "mailto" && url.path == "michael@southwestmushrooms.com") {
                UIApplication.shared.open(url)
            }
        }

        func userContentController(_ userContentController: WKUserContentController,
                                   didReceive message: WKScriptMessage) {
            guard message.frameInfo.isMainFrame,
                  message.frameInfo.request.url?.isFileURL == true else { return }
            if message.name == "gameAudio", let body = message.body as? [String: Any] {
                audio.receive(body)
                if let command = body["command"] as? String, command != "tone",
                   let data = try? JSONSerialization.data(withJSONObject: audio.status),
                   let json = String(data: data, encoding: .utf8) {
                    message.webView?.evaluateJavaScript("window.sporeNativeAudioStatus?.(" + json + ")", completionHandler: nil)
                }
                return
            }
            guard message.name == "impact", let event = message.body as? String else { return }
            switch event {
            case "pick": pick.selectionChanged()
            case "jump": jump.impactOccurred()
            case "hit": hit.impactOccurred()
            case "win": finish.notificationOccurred(.success)
            default: break
            }
        }
    }
}
