# 組込みC++ 演習

## 最初にすること

1. **環境を準備する**：`環境構築手順.md` のうち，自分に合う方法（Ａ〜Ｄ）で進める。GitHub Codespacesで開いている場合は，準備は済んでいる
2. **実行を確かめる**：VS Codeの上端に「構成の事前設定を選択してください」と表示されたら，「演習」を選ぶ。次に，下端の「▷」を押し，一覧から `step1_start` を選ぶ。`[ 5000 ms] 警報ブザー ON` と表示されれば準備は完了である（詳細は `環境構築手順.md` の「動作確認」）
3. **予習を始める**：`prep/予習教材.md` を開く。続けて，演習1〜3（`step1/解説.md`）を**講義の前まで**に終える

## 実行と確認のしかた

どの演習も，**実行は「▷」，合否の確認は `make`** で行う。

| 演習 | 「▷」で選ぶ名前 | 合否の確認（ターミナル） | 読むもの |
|---|---|---|---|
| 予習 | `prep` | `make check-prep` | `prep/予習教材.md` |
| 演習1〜3（必須） | `elearning_step1` | `make check-step1` | `step1/解説.md` |
| 演習4〜8（任意） | `elearning_step2` | `make check-step2` | `step2/解説.md` |
| 演習M-1，M-2（任意） | `elearning_step3` | `make check-step3` | `step3-modern/補足教材.md` |
| Zoom講義の演習 | `step1_start` 〜 `step4_start` | `make check-watch-node` | `watch-node/課題.md` |

- 別の演習に移るときは，「▷」の右にある名前を押して選び直す
- Windowsでは，`make` を「MSYS2 UCRT64」の画面で実行する

# 教材構成

| フォルダ | 内容 | 位置づけ |
| ------ | ------ | ------ |
| `prep/` | 予習教材＋C言語ミニ演習（`予習教材.md`） | **step1の前に各自で実施** |
| `step1/` | コンストラクタ・デストラクタ／メンバー／アクセス制御（`解説.md`） | e-Learning（**必修・講義の前まで**） |
| `step2/` | 継承・仮想関数／名前空間／多重定義・テンプレート（`解説.md`） | e-Learning（任意） |
| `step3-modern/` | `= delete`・スマートポインタ（RAII）（`補足教材.md`） | **発展・オプション（自習推奨）** |
| `watch-node/` | 見守りセンサーノードの演習：enum class／RAII／`std::optional`／constexpr（`課題.md`） | **Zoom講義で使用** |

# 予習（step1の前に実施）

`prep/予習教材.md` を開き，C言語の前提知識チェックと，最後のミニ演習（`prep/problem/byte_store.c`）を終えておく。
e-Learningの演習に入るための準備で，所要時間の目安は30〜60分である。

実行は「▷」で `prep` を選び，合否は `make check-prep` で確かめる。

# 演習説明

## Step1

| 講義資料 | 演習 | 結果 |
| ------ | ------ | ----- |
| - | 初期状態 | コンパイルエラー | 
| コンストラクタとデストラクタ（P21～33）| 演習1-1,2,3 | `is open? Y`<br>`written size = 不定な値`<br>`pos = 0`<br>`pos = 0`<br>`read size = 不定な値`<br>`not same` | 
| メンバー変数とメンバー関数（P34～50）| 演習2-1,2,3 | `is open? Y`<br>`written size = 256`<br>`pos = 256`<br>`pos = 0`<br>`read size = 256`<br>`same` |
| アクセス制御（P51～53）| 演習3 | 出力は２と同じ。<br>main.cppを修正してアクセス制御が効くことを確認。 |

## step2

step2 は任意の課題である。内容が多いため，2つに区切り，**step2a の動作確認を終えてから** step2b に進むとよい。

**step2a（クラスの継承・名前空間）**

| 講義資料 | 演習 | 結果 |
| ------ | ------ | ----- |
| 継承と仮想関数（P60～73）| 演習4-1～4-3 クラスの継承，仮想関数の定義 | 出力の変化なし |
| 名前の衝突を防ぐ「名前空間」（P75～91）| 演習5-1～5-2 名前空間1，演習6 名前空間2 | 出力の変化なし |

→ ここまでで `make check-step2a` がすべてOKになれば step2a は完了である（出力は step1 と同じ）。

**step2b（多重定義・テンプレート）**

| 講義資料 | 演習 | 結果 |
| ------ | ------ | ----- |
| 多重定義とテンプレート（P55～59, 92-103）| 演習7 多重定義 | 通常は変化なし（演習6までと同じ）<br>`data` と `buffer` の型を変えると変化あり。例えば，`long long` では次のようになる<br>`is open? Y`<br>`written size = 2048`<br>`pos = 2048`<br>`pos = 0`<br>`read size = 2048`<br>`same`  |
| - | 演習8 テンプレート化 | 演習7と同じ |

→ `make check-step2b` がすべてOKになれば step2b は完了である。止まったときは `step1/解説.md`，`step2/解説.md` のヒントを参照する。

- 「２組込みシステムとC++」には，対応する演習はない。「３発展的な話題」には，任意の演習 `step3-modern` が対応する

# 演習環境

Zoom講義では **VS Code＋GCC／Clang** を使う。講義の前に `環境構築手順.md` の動作確認まで終えておくこと。
インストールできない場合は GitHub Codespaces を使う。

e-Learningの演習（step1，step2）の環境（wandbox / GitHub Codespaces / ローカル環境）の詳細と期待出力は「４演習.pdf」の「演習環境」および「プログラムの出力例（ステップ１・ステップ２）」のページにある。
本リポジトリは **GitHub Codespaces** に対応している（環境構築は不要で，ブラウザだけで演習できる）。

## GitHub Codespaces での演習手順（受講者向け）

1. GitHubにログインし，受講案内に記載の演習用リポジトリを開く
2. 「Code」→「Codespaces」→「Create codespace on main」をクリック
3. ブラウザ上に VS Code が起動したら，`step1/problem/` 内のファイルを編集する
4. 「▷」で実行し，ターミナルの `make check-step1` で合否を確かめる

ターミナルでは，次のコマンドを使える（VS Code以外の環境でも同じ）。

```sh
make check-step1   # step1 の自動チェック（演習1〜3の完了確認）
make check-step2a  # 演習4〜6だけを演習ごとに確認
make check-step2b  # 演習7，8だけを演習ごとに確認
make check         # prep〜step3 をまとめてチェック
make run-step1     # 「▷」を使わずに実行（run-prep，run-step2，run-step3 も同様）
make run-watch-node T=step1_start  # watch-node を「▷」を使わずに実行
```

- 演習は `step1/problem/`，`step2/problem/`，`step3-modern/problem/` の中のファイルを編集して進める
- Zoom講義の演習は `watch-node/課題.md` を読み，`watch-node/steps/stepN/start/` の中のファイルを編集する（CMakeが必要。Codespacesにはインストール済み）

### 自分のリポジトリを作る場合（GitHubに慣れている方）

- 演習用リポジトリの「Use this template」から自分のリポジトリを作り，そちらでCodespacesを使うこともできる。変更の履歴を残せるほか，プッシュしたときにGitHub Actionsの自動チェックが動く
- 作成するとき，**Visibility で「Private（非公開）」を選べる**。非公開でも，Codespacesの無料枠（月120コア時間，15GB）は同じように使える

GitHub を使いたくない場合は，ローカル環境で演習できる。e-Learningの演習（step1，step2）は **wandbox**（ブラウザのみ）でも実行できるが，Zoom講義の `watch-node/` はwandboxの対象外である。

## 課題の提出（Google Drive）

**ソースコードの zip を Google Drive にアップロード** して提出する。

```sh
make zip          # submission.zip を作成（各ステップの problem ソースを同梱）
```

1. 演習が一区切りついたら，`make check` で自分の解答を確認する
2. `make zip` を実行すると，リポジトリ直下に `submission.zip` ができる
   （`prep/problem`，`step1/problem`，`step2/problem`，`step3-modern/problem` の `.c/.cpp/.h` と，`watch-node/steps/*/start` の `.cpp/.hpp` を同梱。ビルド生成物と解答は含まない）
3. Codespacesの場合は，左の一覧で `submission.zip` を右クリックし，「ダウンロード」を選んで手元に保存する
4. ファイル名に **氏名** を付けて（例：`YamadaTaro.zip`），指定の **Google Drive 提出先フォルダ** にアップロードする

> 提出先フォルダ： `<Google Drive の提出先URL>`（講師が案内）

## 自動チェック（自分で確認するためのもの）

- `make check-prep` 〜 `make check-step3` で，コンパイル・実行結果・アクセス制御（演習3）・名前空間（演習5）・`= delete`（演習M-1）を自分で確認できる
- `make check-watch-node` は，watch-node の各段階の実行結果を確認する（`make check` には含まれない）
- 自分のリポジトリにプッシュした場合は，GitHub Actions でも同じチェックが動き，コミットの横に ✓ / ✗ が表示される（任意。提出は上記の Google Drive で行う）
- 初期状態ではチェックは失敗する。演習を進めると，順に OK が増える
- `make check` は，途中に NG があっても step3 まで続けて確認する。任意の演習（step2，step3）に取り組まない場合は，その部分が NG のままでよい
- 演習7で `data` と `buffer` の型を変更した場合，`written size` と `read size` は型に応じて変わる（チェックは型に依存しない項目だけを確認する）

※ Codespaces の無料枠は個人アカウントで月120コア時間（2コアマシンで60時間）で，1日の講座であれば十分である。
