import SwiftUI

struct PSSettingsPage: View {
    @EnvironmentObject private var appLanguage: AppLanguageStore
    @State private var draftLanguage: AppLanguage = .simplifiedChinese
    @State private var showSavedBanner = false
    @State private var toastTask: Task<Void, Never>? = nil

    var body: some View {
        Form {
            Section {
                VStack(alignment: .leading, spacing: 8) {
                    Text(appLanguage.text(.languageSettingsTitle))
                        .font(.title2)
                        .fontWeight(.semibold)
                    Text(appLanguage.text(.languageSettingsDescription))
                        .foregroundStyle(.secondary)
                }
                .padding(.vertical, 4)
            }

            Section(appLanguage.text(.appLanguageLabel)) {
                Picker(appLanguage.text(.appLanguageLabel), selection: $draftLanguage) {
                    ForEach(AppLanguage.allCases, id: \.self) { language in
                        Text(language.localizedName(in: appLanguage.current))
                            .tag(language)
                    }
                }
                .pickerStyle(.radioGroup)

                Text(appLanguage.text(.appLanguageDescription))
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }

            MagneticConnectionSettings()

            #if DEBUG
            Section("开发者工具") {
                NavigationLink(value: Router.Destination.modelTest) {
                    Label("模型测试", systemImage: "cpu")
                }
            }
            #endif
        }
        .formStyle(.grouped)
        .navigationTitle(appLanguage.text(.settings))
        .toolbar {
            ToolbarItem(placement: .primaryAction) {
                Button(appLanguage.text(.save)) {
                    appLanguage.apply(draftLanguage)
                    showSavedToast()
                }
                .keyboardShortcut(.defaultAction)
            }
        }
        .overlay(alignment: .bottom) {
            if showSavedBanner {
                Text(appLanguage.text(.saveSuccess))
                    .font(.caption)
                    .padding(.horizontal, 10)
                    .padding(.vertical, 6)
                    .background(.regularMaterial, in: Capsule())
                    .padding(.bottom, 14)
                    .transition(.move(edge: .bottom).combined(with: .opacity))
            }
        }
        .onAppear {
            draftLanguage = appLanguage.current
        }
        .onDisappear {
            toastTask?.cancel()
        }
        .onChange(of: appLanguage.current) { _, newLanguage in
            draftLanguage = newLanguage
        }
    }

    private func showSavedToast() {
        toastTask?.cancel()
        withAnimation(.easeOut(duration: 0.2)) {
            showSavedBanner = true
        }

        toastTask = Task {
            try? await Task.sleep(for: .seconds(1.2))
            guard !Task.isCancelled else { return }
            withAnimation(.easeOut(duration: 0.2)) {
                showSavedBanner = false
            }
        }
    }
}