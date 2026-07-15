# Git 基本指令速查

个人日常操作手册。按场景分组，按需查阅。

---

## 一、一次性配置

```bash
# 全局身份 (第一次装 git 必做)
git config --global user.name  "你的名字"
git config --global user.email "you@example.com"

# 查看当前配置
git config --list
git config user.name           # 查单项

# 常用可选项
git config --global init.defaultBranch main       # 新仓库默认分支叫 main
git config --global core.autocrlf true            # Windows 推荐: 提交转 LF, 检出转 CRLF
git config --global pull.rebase false             # pull 用 merge (默认); 想 rebase 改 true
git config --global credential.helper manager     # Windows 凭据管理器存令牌
```

作用域: `--global` = 当前用户 · `--local` (默认) = 当前仓库 · `--system` = 全机

---

## 二、创建 / 克隆仓库

```bash
git init                         # 当前目录变成 git 仓库
git init -b main                 # 同上, 但初始分支叫 main

git clone <url>                  # 克隆到同名目录
git clone <url> myapp            # 克隆到 myapp/
git clone --depth 1 <url>        # 浅克隆 (只要最新一次提交, 节省流量)
```

---

## 三、日常改动三板斧: **看 → 加 → 提**

```bash
# 1. 看
git status                       # 当前有什么改动
git status -s                    # 简短版 (M=修改 A=新增 D=删除 ??=未跟踪)
git diff                         # 未 add 的改动
git diff --staged                # 已 add 但未 commit 的改动
git diff HEAD                    # 两者合起来 (工作区 vs 最后一次提交)

# 2. 加 (staging)
git add file.c                   # 加单个文件
git add code/                    # 加整个目录
git add .                        # 加当前目录所有改动
git add -A                       # 加仓库全部改动 (含删除)
git add -p                       # 交互式选块 add (推荐, 精细控制)

git restore --staged file.c      # 从暂存区撤下 (相当于旧的 git reset HEAD file)

# 3. 提交
git commit -m "feat: 加了电机 PWM 驱动"
git commit -am "..."             # -a = 自动 add 已跟踪的改动 (不含新文件), 一步完成
git commit --amend               # 修改最近一次提交 (改信息 or 追加文件)
git commit --amend --no-edit     # 追加文件但不改提交信息
```

**推荐提交类型前缀** (Conventional Commits): `feat` · `fix` · `refactor` · `docs` · `test` · `chore` · `perf` · `ci`

---

## 四、撤销 / 恢复

```bash
# 丢弃工作区改动 (未 add 的)
git restore file.c               # 撤单个文件到最近一次提交状态
git restore .                    # 全撤 (谨慎, 未 add 的改动没了)

# 从暂存区撤下但保留改动
git restore --staged file.c

# 撤销最近一次提交
git reset --soft HEAD~1          # 撤提交, 保留改动 + 保留 add 状态
git reset --mixed HEAD~1         # 撤提交, 保留改动, 清 add 状态 (默认)
git reset --hard HEAD~1          # ⚠️ 撤提交, 全部改动丢失, 慎用

# 已推送的提交要"反向撤销" (更安全, 保留历史)
git revert <commit>              # 生成一个新提交, 内容是把那次改动反过来
```

**误操作救命**: `git reflog` 显示所有 HEAD 移动历史 → 找到 SHA → `git reset --hard <sha>` 回去。

---

## 五、查看历史

```bash
git log                          # 完整历史
git log --oneline                # 一行一条
git log --oneline --graph --all  # 图形化看分支 (推荐)
git log -p file.c                # 看某文件的历史 + 每次改了啥
git log -n 5                     # 最近 5 条
git log --since="2 weeks ago"

git show <commit>                # 看某次提交的具体改动
git show HEAD                    # 最新一次
git show HEAD~2                  # 倒数第 3 次

git blame file.c                 # 每一行是谁哪次改的
```

`HEAD` = 当前分支最新提交 · `HEAD~1` = 上一次 · `HEAD~N` = 往前 N 次

---

## 六、分支

```bash
# 查看
git branch                       # 本地分支
git branch -a                    # 含远程分支
git branch -vv                   # 显示每个分支追踪的远程

# 创建 / 切换
git switch main                  # 切到 main (新语法, 推荐)
git switch -c feature-x          # 新建并切换 (-c = create)
git switch -                     # 切回上一个分支

# 旧写法 (仍能用)
git checkout main
git checkout -b feature-x

# 删除
git branch -d feature-x          # 已合并才删
git branch -D feature-x          # ⚠️ 强删 (未合并也删)

# 改名
git branch -m old new            # 改别的分支
git branch -M main               # 改当前分支为 main

# 合并
git switch main
git merge feature-x              # 把 feature-x 合到当前分支 (main)

# 变基 (让历史成一条直线)
git switch feature-x
git rebase main                  # ⚠️ 已推送的分支不要 rebase
```

冲突时: 编辑冲突文件 → `git add` 冲突文件 → `git commit` (merge) 或 `git rebase --continue` (rebase) · 想放弃: `git merge --abort` / `git rebase --abort`

---

## 七、远程仓库

```bash
# 看
git remote -v                    # 列出所有 remote

# 加 / 改 / 删
git remote add origin <url>
git remote set-url origin <url>  # 换 URL (换令牌时用)
git remote remove origin

# 拉
git fetch origin                 # 只下载, 不合并 (安全)
git pull                         # fetch + merge (等于两步合一)
git pull --rebase                # fetch + rebase (历史更干净)

# 推
git push                         # 推当前分支到追踪的远程分支
git push -u origin main          # 首次推, 建立追踪关系 (以后直接 git push)
git push origin feature-x        # 推指定分支
git push --tags                  # 推所有标签
git push --force-with-lease      # ⚠️ 强推 (比 --force 安全, 会检查别人有没有新推)
```

**多远程** (比如同时推 GitHub 和 Gitee):
```bash
git remote add gitee  https://gitee.com/xxx/repo.git
git remote add github https://github.com/xxx/repo.git
git push gitee main
git push github main
```

---

## 八、标签 (发版用)

```bash
git tag                          # 列所有 tag
git tag v1.0.0                   # 打轻量 tag
git tag -a v1.0.0 -m "首个稳定版"  # 打带说明的 tag (推荐)
git push origin v1.0.0           # 推单个 tag
git push --tags                  # 推所有 tag
git tag -d v1.0.0                # 删本地 tag
git push origin :refs/tags/v1.0.0 # 删远程 tag
```

---

## 九、暂存现场 (stash)

改到一半要切分支处理别的事时用:

```bash
git stash                        # 存起来, 工作区变干净
git stash push -m "写到一半的电机代码"  # 带说明
git stash list                   # 看有几个 stash
git stash pop                    # 恢复最近一个并删掉
git stash apply                  # 恢复但保留 stash (可多次用)
git stash drop                   # 删掉最近一个
git stash clear                  # 全删
```

---

## 十、`.gitignore`

放仓库根目录, 每行一条规则:

```gitignore
# 注释
*.log                # 所有 .log
build/               # build 目录整个忽略
!important.log       # 例外: 保留 important.log
keil/Objects/        # 具体路径
**/temp              # 任意深度的 temp 目录
```

已经 track 的文件加进 `.gitignore` **不生效**, 需要:
```bash
git rm --cached file.log         # 停止跟踪但保留本地文件
```

---

## 十一、常见工作流

### 每天开工
```bash
git switch main
git pull                         # 拉最新
git switch -c feature-xxx        # 开新分支干活
```

### 干完活
```bash
git status                       # 确认改了啥
git add -p                       # 精挑细选加进 stage
git commit -m "feat: xxx"
git push -u origin feature-xxx   # 首次推
# ↑ 之后同一分支的提交就直接 git push
```

### 合并回主分支
```bash
git switch main
git pull
git merge feature-xxx
git push
git branch -d feature-xxx        # 删本地已合并分支
git push origin --delete feature-xxx  # 删远程分支
```

### 拉别人的代码但本地有改动
```bash
git stash                        # 暂存本地改动
git pull
git stash pop                    # 恢复改动
# 若冲突, 手动改, 然后 git add + commit
```

---

## 十二、给你这个仓库的日常模板

```bash
# 每次改完代码 (你项目里最常用的三步)
git status
git add .
git commit -m "feat: xxx"
git push
```

调试完写 `doc/NN-xxx.md` 后:
```bash
git add doc/
git commit -m "docs: 记录 xxx 调试过程"
git push
```

换 Gitee 令牌后更新 remote:
```bash
# 方案 A: 令牌明文写在 URL 里 (方便, 但会存在 .git/config)
git remote set-url origin https://ahu_5_0:<新令牌>@gitee.com/ahu_5_0/small_car.git

# 方案 B: 走系统凭据管理器 (推荐, 令牌不落盘)
git config --global credential.helper manager
git remote set-url origin https://gitee.com/ahu_5_0/small_car.git
# 下次 push 时弹窗输入用户名 + 令牌, 之后自动记住
```

---

## ⚠️ 危险操作清单 (用之前想清楚)

| 命令 | 后果 |
|------|------|
| `git reset --hard`     | 丢弃所有未提交改动, 无法恢复 |
| `git clean -fd`        | 删掉所有未跟踪文件/目录 |
| `git push --force`     | 覆盖远程历史, 别人的提交可能丢 |
| `git branch -D`        | 强删未合并分支, 提交可能变成"孤儿" |
| `git rebase` 已推分支  | 别人拉过就会打架 |
| `git commit --amend` 已推提交 | 同上 |

**救命符**: 只要还没 `git gc`, 用 `git reflog` 几乎都能找回来。

---

## 十三、看不懂时

```bash
git help <命令>                  # 详细手册, 如 git help commit
git <命令> -h                    # 简短帮助
git status                       # 大多数时候 git 自己会提示下一步该干啥, 认真读它的输出
```
