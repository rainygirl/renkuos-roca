/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */

#include "Strings.h"

#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

#include <stdlib.h>
#include <string.h>

#include <map>

namespace {

struct Translation {
	const char* en;
	const char* it;
	const char* ko;
	const char* ja;
};

// Korean is written in 합니다체; Japanese in です/ます.
const Translation kTranslations[] = {
	{ "Project", "Progetto", "프로젝트", "プロジェクト" },
	{ "Add project" "\xE2\x80\xA6", "Aggiungi progetto" "\xE2\x80\xA6",
		"프로젝트 추가" "\xE2\x80\xA6", "プロジェクトを追加" "\xE2\x80\xA6" },
	{ "Remove project", "Rimuovi progetto", "프로젝트 제거",
		"プロジェクトを削除" },
	{ "New shell tab", "Nuova scheda shell", "새 셸 탭", "新しいシェルタブ" },
	{ "New Claude tab", "Nuova scheda Claude", "새 Claude 탭",
		"新しい Claude タブ" },
	{ "Close tab", "Chiudi scheda", "탭 닫기", "タブを閉じる" },
	{ "Next tab", "Scheda successiva", "다음 탭", "次のタブ" },
	{ "Previous tab", "Scheda precedente", "이전 탭", "前のタブ" },
	{ "Sign in with R Chromium",
		"Accedi con R Chromium",
		"R Chromium으로 로그인",
		"R Chromium でログイン" },
	{ "Open all links in R Chromium",
		"Apri tutti i link in R Chromium",
		"모든 링크를 R Chromium으로 열기",
		"すべてのリンクを R Chromium で開く" },
	{ "About R oca", "Informazioni su R oca", "R oca 정보", "R oca について" },
	{ "Quit", "Esci", "종료", "終了" },
	{ "Edit", "Modifica", "편집", "編集" },
	{ "Copy", "Copia", "복사", "コピー" },
	{ "Paste", "Incolla", "붙여넣기", "貼り付け" },
	{ "Select all", "Seleziona tutto", "모두 선택", "すべて選択" },
	{ "Choose", "Scegli", "선택", "選択" },
	{ "Shell", "Shell", "셸", "シェル" },
	{ "No projects yet.\n\nProject > Add project" "\xE2\x80\xA6"
		" opens a folder: its first tab runs Claude Code, + opens a shell "
		"in the same folder.",
		"Ancora nessun progetto.\n\nProgetto > Aggiungi progetto"
		"\xE2\x80\xA6 apre una cartella: la prima scheda avvia Claude "
		"Code, + apre una shell nella stessa cartella.",
		"아직 프로젝트가 없습니다.\n\n프로젝트 > 프로젝트 추가"
		"\xE2\x80\xA6로 폴더를 여세요. 첫 탭에서 Claude Code가 켜지고, "
		"+를 누르면 같은 폴더에서 셸이 열립니다.",
		"プロジェクトはまだありません。\n\nプロジェクト > "
		"プロジェクトを追加" "\xE2\x80\xA6 でフォルダを開きます。最初の"
		"タブで Claude Code が起動し、+ で同じフォルダのシェルが開きます。" },
	{ "No tabs. + opens a shell; Project > New Claude tab starts Claude Code.",
		"Nessuna scheda. + apre una shell; Progetto > Nuova scheda Claude "
		"avvia Claude Code.",
		"열린 탭이 없습니다. +는 셸을 열고, 프로젝트 > 새 Claude 탭은 "
		"Claude Code를 켭니다.",
		"タブがありません。+ でシェルを開き、プロジェクト > 新しい Claude "
		"タブで Claude Code を起動します。" },
	{ "Starting Claude Code" "\xE2\x80\xA6", "Avvio di Claude Code"
		"\xE2\x80\xA6", "Claude Code를 켜는 중" "\xE2\x80\xA6",
		"Claude Code を起動中" "\xE2\x80\xA6" },
	{ "Claude Code is ready.", "Claude Code è pronto.",
		"Claude Code가 준비되었습니다.", "Claude Code の準備ができました。" },
	{ "Claude is working" "\xE2\x80\xA6", "Claude sta lavorando"
		"\xE2\x80\xA6", "Claude가 일하는 중입니다" "\xE2\x80\xA6",
		"Claude が作業中です" "\xE2\x80\xA6" },
	{ "Claude is waiting for your answer.",
		"Claude aspetta la tua risposta.",
		"Claude가 답변을 기다리고 있습니다.",
		"Claude があなたの回答を待っています。" },
	{ "Claude has finished.", "Claude ha finito.",
		"Claude가 일을 마쳤습니다.", "Claude が作業を終えました。" },
	{ "%1: Claude is waiting for your answer.",
		"%1: Claude aspetta la tua risposta.",
		"%1: Claude가 답변을 기다리고 있습니다.",
		"%1: Claude があなたの回答を待っています。" },
	{ "%1: Claude has finished.", "%1: Claude ha finito.",
		"%1: Claude가 일을 마쳤습니다.", "%1: Claude が作業を終えました。" },
	{ "waiting", "in attesa", "답변 대기", "回答待ち" },
	{ "working", "al lavoro", "작업 중", "作業中" },
	{ "done", "finito", "완료", "完了" },
	{ "error", "errore", "오류", "エラー" },
	{ "Claude stopped with an error.", "Claude si è fermato per un errore.",
		"Claude가 오류로 멈췄습니다.", "Claude がエラーで止まりました。" },
	{ "Claude Code is not installed. See "
		"https://github.com/rainygirl/renkuos-claude-cli",
		"Claude Code non è installato. Vedi "
		"https://github.com/rainygirl/renkuos-claude-cli",
		"Claude Code가 설치되어 있지 않습니다. "
		"https://github.com/rainygirl/renkuos-claude-cli 를 참고하세요.",
		"Claude Code がインストールされていません。"
		"https://github.com/rainygirl/renkuos-claude-cli を参照してください。" },
	{ "Remove \"%1\" from the list? The folder is not touched; its tabs "
		"are closed.",
		"Rimuovere \"%1\" dall'elenco? La cartella non viene toccata; le sue "
		"schede vengono chiuse.",
		"\"%1\"을(를) 목록에서 제거하시겠습니까? 폴더는 그대로 두고 탭만 "
		"닫습니다.",
		"\"%1\" を一覧から削除しますか? フォルダはそのままで、タブだけを"
		"閉じます。" },
	{ "Remove", "Rimuovi", "제거", "削除" },
	{ "A program is still running in this tab. Close it anyway?",
		"Un programma è ancora in esecuzione in questa scheda. Chiuderla "
		"comunque?",
		"이 탭에서 아직 프로그램이 실행 중입니다. 그래도 닫으시겠습니까?",
		"このタブではまだプログラムが動いています。それでも閉じますか?" },
	{ "Cancel", "Annulla", "취소", "キャンセル" },
	{ "Quit R oca? Every tab, Claude Code included, is closed.",
		"Uscire da R oca? Tutte le schede, Claude Code compreso, vengono "
		"chiuse.",
		"R oca를 종료하시겠습니까? Claude Code를 포함해 모든 탭이 닫힙니다.",
		"R oca を終了しますか? Claude Code を含むすべてのタブが閉じられます。" },
	{ "R oca: Claude is waiting", "R oca: Claude in attesa",
		"R oca: Claude 답변 대기", "R oca: Claude 回答待ち" },
	{ "R oca: Claude finished", "R oca: Claude ha finito",
		"R oca: Claude 완료", "R oca: Claude 完了" },
	{ "OK", "OK", "확인", "OK" },
	{ "One window for your projects: each opens in its own folder, its first "
		"tab runs Claude Code and + opens a shell beside it. R oca tells you "
		"when Claude is waiting for an answer and when it has finished.\n\n"
		"The terminal is Haiku's Terminal (MIT license).",
		"Una finestra per i tuoi progetti: ognuno si apre nella sua cartella, "
		"la prima scheda avvia Claude Code e + apre una shell accanto. R oca "
		"ti avvisa quando Claude aspetta una risposta e quando ha finito."
		"\n\nIl terminale è il Terminal di Haiku (licenza MIT).",
		"프로젝트를 한 창에서 다룹니다. 프로젝트마다 그 폴더에서 열리고, 첫 "
		"탭에서 Claude Code가 켜지며, +를 누르면 옆에 셸이 열립니다. Claude가 "
		"답변을 기다릴 때와 일을 마쳤을 때 알려 줍니다.\n\n터미널은 Haiku의 "
		"Terminal입니다(MIT 라이선스).",
		"プロジェクトを一つのウィンドウで扱います。各プロジェクトはそのフォルダで"
		"開き、最初のタブで Claude Code が起動し、+ で隣にシェルが開きます。"
		"Claude が回答を待っているときと作業を終えたときに知らせます。\n\n"
		"ターミナルは Haiku の Terminal です(MIT ライセンス)。" },
};


std::string
DetectLanguage()
{
	const char* forced = getenv("ROCA_LANG");
	if (forced != NULL && forced[0] != '\0')
		return std::string(forced, 0, 2);

	// The Locale preferences' own settings file. BLocaleRoster would read the
	// same list, but it lives in liblocale on older Haiku and in libbe on
	// newer, and one binary should run on both.
	BPath path;
	BMessage languages;
	BFile file;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK
		&& path.Append("Locale settings") == B_OK
		&& file.SetTo(path.Path(), B_READ_ONLY) == B_OK
		&& languages.Unflatten(&file) == B_OK) {
		const char* language;
		for (int32 i = 0; languages.FindString("language", i, &language) == B_OK;
				i++) {
			std::string code(language, 0, 2);
			if (code == "en" || code == "it" || code == "ko" || code == "ja")
				return code;
		}
	}
	return "en";
}


const std::string&
Language()
{
	static const std::string language = DetectLanguage();
	return language;
}


const std::map<std::string, const char*>&
Table()
{
	static std::map<std::string, const char*> table;
	if (!table.empty() || Language() == "en")
		return table;
	for (size_t i = 0; i < sizeof(kTranslations) / sizeof(kTranslations[0]);
			i++) {
		const Translation& t = kTranslations[i];
		const char* text = Language() == "it" ? t.it
			: Language() == "ko" ? t.ko : t.ja;
		table[t.en] = text;
	}
	return table;
}

} // namespace


const char*
T(const char* english)
{
	const std::map<std::string, const char*>& table = Table();
	std::map<std::string, const char*>::const_iterator found
		= table.find(english);
	return found == table.end() ? english : found->second;
}


std::string
TF(const char* english, const std::string& a1, const std::string& a2,
	const std::string& a3)
{
	std::string text = T(english);
	const std::string* args[] = { &a1, &a2, &a3 };
	for (size_t pos = 0; (pos = text.find('%', pos)) != std::string::npos;) {
		if (pos + 1 < text.size() && text[pos + 1] >= '1'
			&& text[pos + 1] <= '3') {
			const std::string& value = *args[text[pos + 1] - '1'];
			text.replace(pos, 2, value);
			pos += value.size();
		} else
			pos++;
	}
	return text;
}


const char*
CurrentLanguage()
{
	return Language().c_str();
}
