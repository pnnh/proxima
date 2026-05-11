import AppKit
import Cocoa
import Logging
import MTKepler
import SwiftData
import SwiftUI
import Foundation

@main
struct KeplerApp: App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) var appDelegate

    @StateObject private var router = Router()
    @StateObject private var appLanguage = AppLanguageStore()
    var sharedModelContainer: ModelContainer = {
        let schema = Schema([
            Item.self,
            SavedFolder.self
        ])
        let modelConfiguration = ModelConfiguration(
            schema: schema,
            isStoredInMemoryOnly: false
        )

        do {
            return try ModelContainer(
                for: schema,
                configurations: [modelConfiguration]
            )
        } catch {
            fatalError("Could not create ModelContainer: \(error)")
        }
    }()
    var body: some Scene {
        WindowGroup {
            NavigationStack(path: $router.navPath) {
                PSMainPage()
                    .navigationDestination(for: Router.Destination.self) {
                        destination in
                        switch destination {
                        case .files:
                            PSFilesView().navigationBarBackButtonHidden(true)
                        case .notes(let owner):
                            PSNotesPage(ownerName: owner)
                                .navigationBarBackButtonHidden(true)
                        case .images:
                            PSImagePage().navigationBarBackButtonHidden(true)
                        case .settings:
                            PSSettingsPage()
                        case .modelTest:
                            PSModelTestPage().navigationBarBackButtonHidden(true)
                        default:
                            PSMainPage().navigationBarBackButtonHidden(true)
                        }
                    }
            }.padding(0)
                .frame(
                    minWidth: 0,
                    maxWidth: .infinity,
                    minHeight: 0,
                    maxHeight: .infinity,
                    alignment: .topLeading
                )
                .environmentObject(router)
                .environmentObject(appLanguage)
                .environment(\.locale, Locale(identifier: appLanguage.current.localeIdentifier))
                .background(Color.gray)
        }
//        .windowResizability(.contentMinSize)
        .defaultSize(width: 1024, height: 768)
        .windowToolbarStyle(.unified(showsTitle: false))
        .modelContainer(sharedModelContainer)

    }
}

class AppDelegate: NSObject, NSApplicationDelegate {

    func applicationDidFinishLaunching(_ notification: Notification) {
        // 尝试调用C++侧的日志打印
        MTKepler.kepler.KPLogger.LogInfo("Call From Swift")

        // 尝试调用SPM里的Swift-log来打印日志
        let logger = Logger(label: "xyz.huable.kepler.main")
        logger.info("Hello Kepler")

        WorkerService.shared.start()
    }
}
