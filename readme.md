
## 👤 About Myself

Hello, my name is Xavier.

I am a **Gameplay Programmer** specialized in **Unreal Engine**, with a strong focus on gameplay systems for both single-player and multiplayer experiences.

My main strength is gameplay programming: designing, implementing, and refining mechanics that feel responsive, scalable, and fun to play. Multiplayer gameplay, replication, and authoritative server logic are areas where I feel particularly confident, and they represent the core of my professional skill set.

At the same time, I consider myself an Unreal Engine generalist. Over the years, I have worked across most areas of the engine, including animation systems, abilities, networking, movement, UI integration, and overall gameplay architecture. This allows me to approach problems with a holistic mindset, understanding how different systems interact rather than treating them in isolation.

I have been working with Unreal Engine for about five years, driven by a genuine passion for game development. What motivates me the most is building systems that are not only technically solid, but also readable, maintainable, and ready to scale in a real production environment.

I enjoy challenging projects, especially those that push me to solve complex gameplay or multiplayer problems. I am always curious, always experimenting, and constantly refining my approach to gameplay architecture and performance.

To demonstrate my skills, I invite you to try **Soul Game**.

**Soul Hunter** is a non-profit, open-source gameplay prototype entirely developed by me in Unreal Engine. The goal is simple: players must collect as many souls as possible before their opponents, within a limited time frame.

All core systems are implemented using Unreal Engine's **Gameplay Ability System**, including abilities, attributes, buffs, and temporary powers. For multiplayer, the game uses a custom **Replication Graph** setup to replicate only what each player is allowed to see. This improves performance, reduces bandwidth usage, and helps prevent cheating by design.

Soul Hunter exists as a technical showcase: a way to demonstrate clean gameplay architecture, readable systems, and efficient multiplayer replication.

If you are looking for a gameplay programmer who truly enjoys building systems, solving hard problems, and pushing gameplay quality forward, I would be excited to take on a new challenge.

Thank you for your time, and I hope you enjoy the project.

---

## 📬 Contacts

* Discord: **xavier1995_**
* LinkedIn: https://www.linkedin.com/in/saverio-fontana-1a9308159/

If you have feedback, technical questions, or would like to discuss gameplay systems, networking, or software architecture, feel free to reach out.

And no, I didn't link the wrong LinkedIn profile 🙂 \
My professional background is in DevOps Engineering, while this is a personal project created to explore gameplay programming, multiplayer systems, and game architecture.

---

## ⚔️ Soul Hunter

**Soul Hunter** is a non-profit, open-source gameplay prototype created to showcase my skills as a **Gameplay Programmer**.

The project focuses on **advanced movement systems**, **perception-driven gameplay mechanics**, and **competitive score-based design**, all built around a fast-paced **movement-driven experience** with a strong emphasis on traversal, spatial awareness, and multiplayer fairness.

---

## 🎞 Animation & Movement Foundation

For character locomotion and animations, the project leverages **Epic Games' Gameplay Animation Sample**, which has been integrated, extended, and adapted to support the specific traversal and movement needs of *Soul Game*:

- **Gameplay Animation Sample**  
  https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016

The animation framework is used as a technical base and expanded with custom gameplay logic, abilities, and movement rules.

---

## 🌐 Session Management

Multiplayer session creation, discovery, and joining are built using the **Advanced Sessions Plugin**, which extends Unreal Engine's online session framework with additional Blueprint-accessible functionality and Steam integration support.

The plugin is used to streamline multiplayer workflows and provide a more complete session management layer for development and testing purposes, including:

- Session creation and destruction
- Session discovery
- Custom session settings
- Steam session integration
- Multiplayer testing workflows

**Advanced Sessions Plugin**  
https://github.com/mordentral/AdvancedSessionsPlugin

All other networking systems, gameplay replication, multiplayer game flow, matchmaking configuration, actor relevancy rules, and bandwidth optimization are implemented directly within *Soul Game* using native C++, Blueprint scripting where appropriate, and a custom Replication Graph implementation.


> [!IMPORTANT]
> ### Steam Dedicated Server Fix (UE 5.6)
>
> Soul Game includes a documented engine-level fix for Steam dedicated server session creation when using **OnlineSubsystemSteam** and **SteamSockets**.
>
> For implementation details and engine modifications, see:
>
> * [Steam Dedicated Server Session Creation Fix](Docs/SteamDedicatedServerSessionCreationFix.md)
---

## Common UI & Input Routing

Soul Game uses Unreal Engine's **Common UI** framework as the foundation for the entire user interface layer.

Menus, HUD widgets, navigation flow, input mode changes, and gamepad-friendly UI behavior are managed through Common UI so the project can keep keyboard, mouse, and controller interactions consistent across gameplay screens and frontend menus.

> [!NOTE]
> When testing gamepad input with Steam using Spacewar (`AppID 480`), disable **Steam Input** for Spacewar. If Steam Input remains enabled, the gamepad may not be passed through correctly to the game.

---

## ⚙️ Gameplay Framework & Networking

Core gameplay logic is built on top of Unreal Engine’s **Gameplay Ability System (GAS)**, using the **Ability System Component** and the full Gameplay Ability framework to implement:

- Player abilities  
- Perception mechanics  
- Attributes and buffs  
- Temporary ability granting  
- Player state management  

The project also makes extensive use of Unreal Engine’s **Replication Graph** to efficiently replicate only the gameplay-relevant actors for each player.

Instead of marking all souls as *Always Relevant* and simply hiding them client-side, souls are **replicated selectively per player** based on perception rules.  
This design:
- Improves network performance  
- Reduces unnecessary bandwidth usage  
- Helps **prevent cheating**, as clients have no knowledge of souls they are not allowed to perceive  

---

> ⚠️ **Disclaimer**  
> This project is **non-commercial** and **open source**.  
>  
> The project uses Epic Games' Unreal Engine assets (e.g. the Unreal Mannequin).  
> These assets are provided under the **Unreal Engine EULA** and are not redistributed outside of this Unreal Engine project.  
>  
> The project exists solely for **educational, technical demonstration, and portfolio purposes**.

---

## 🌍 Localization

The project uses Unreal Engine's **Localization Dashboard** to localize both **game text** and **voice-over audio**.

### Supported Languages

* 🇬🇧 English
* 🇮🇹 Italian
* 🇫🇷 French
* 🇪🇸 Spanish

The localization pipeline supports:

* User interface text
* Gameplay messages
* Tutorial dialogues
* Voice-over audio assets

> ⚠️ **Important**
>
> Audio and localization data should not be tested in **PIE**.
> Some localization features, especially localized audio playback, may not behave correctly when running in Play In Editor.
>
> For accurate localization testing, use Standalone Game or a packaged build.

---

## 🎮 Core Gameplay

The main objective of *Soul Game* is simple but challenging:

> **Collect as many souls as possible within a limited time frame.**

Players traverse complex vertical and horizontal environments using **advanced traversal mechanics**, **precision jumps**, and **acrobatic movement** to reach souls scattered throughout the level.

Falling off the map results in:
- Immediate death  
- A short respawn delay  
- Respawn at a safe checkpoint  

This creates a constant **risk–reward loop**, pushing players to balance speed, precision, and exploration.

---

## 👻 Soul Types & Perception Mechanics

The game features **three distinct soul types**, each governed by different visibility and perception rules:

### 🔹 Pure Souls (1 pt)
- Always visible to all players  
- Represent the core collectible resource  

### ❄️ Frost Souls (2 pt)
- Invisible by default  
- Can only be **perceived using specific perception abilities**  
- Encourage strategic ability usage and map knowledge  

### 🔥 Ember Souls (3 pt)
- Invisible by default  
- Require **advanced or alternative perception abilities**  
- Typically placed in high-risk or hard-to-reach areas  

These mechanics introduce **information asymmetry**, rewarding players who master perception timing, ability usage, and movement efficiency.

---

## ✨ Abilities & Attributes

### 🔮 Core Abilities

**Perception Abilities**
- Allow players to perceive **Frost** or **Ember** souls  
- Granted **temporarily** by collecting specific buffs  
- Active only for a limited duration  

**Repulsion Abilities**
- **Repulsion Orb**: an offensive projectile that launches players away in the direction of impact
- **Repulsion Shield**: a defensive and offensive ability that can push nearby players away and, when activated with proper timing, block incoming Repulsion Orbs
- Both abilities consume **Concentration**
- Their effectiveness scales dynamically with the player's current **Concentration** and **Stamina** values
- Higher Perception and Stamina result in a stronger repulsion effect

### 📊 Attributes
- **Concentration**  
  Controls how long perception abilities remain active before depleting  

- **Stamina**  
  Governs sprinting, climbing, and hanging from ledges or environmental grips  

All abilities and attributes are implemented using **Gameplay Ability System best practices**.

---

## 🧗 Movement & Traps

Movement is a central pillar of the experience:
- Precision jumping  
- Mid-air control  
- Vertical traversal  
- Momentum-based decision making  

In addition to traversal challenges, the environments also feature **Repulsion Traps** that players must observe, anticipate, and avoid while maintaining momentum.

Repulsion Traps can be:
- Permanently active
- Activated intermittently
- Triggered through buttons placed within the level

These traps expand the movement and positioning gameplay by creating dynamic hazards that interact with the same repulsion mechanics used by player abilities.

---

## 📜 License & Usage

- ✅ Open Source (code)

The codebase is intended to:
- Demonstrate gameplay architecture and clean code practices  
- Showcase advanced movement and traversal systems  
- Highlight perception-based gameplay mechanics  
- Illustrate practical, production-oriented use of **Gameplay Ability System**  
- Demonstrate efficient multiplayer replication using **Replication Graph**  
- Serve as a technical portfolio piece  

---

## 🚀 Project Goals

- Showcase advanced **gameplay programming skills**  
- Demonstrate real-world usage of **GAS** and **Replication Graph**  
- Explore perception-driven multiplayer mechanics  
- Build a scalable, modular, and maintainable gameplay framework  
- Provide a clean, readable, and extensible codebase  

---

## 📚 Technical Documentation & Extensions

If you are interested in extending the project or understanding its internal architecture, please refer to:

* [Technical Extension Guide](Docs/TechnicalExtensionGuide.md)

The guide provides an overview of the project's technical architecture and explains how major gameplay systems are organized and interact with each other, including:

* Gameplay Ability System integration
* Replication Graph architecture
* Multiplayer game flow
* Player abilities and attributes
* Perception and soul replication systems
* Guidelines for extending gameplay features and adding new mechanics

It is recommended reading before implementing new gameplay systems or modifying existing ones.

---

## 🎭 Concept Art & Audio Concepts

Want to imagine the game beyond the current prototype? Take a look at the early visual and audio references in the [ConceptArt](ConceptArt/readme.md) folder.

These files are AI-generated pre-production concepts, used as inspiration for possible characters, environments, collectibles, mood, and voice direction:

* [Soul concepts](ConceptArt/SoulsConcept.png)
* [Cathedral environment](ConceptArt/Level/Cathedral.png)
* [Fortress environment](ConceptArt/Level/Fortress.png)
* [Gothic city environment](ConceptArt/Level/GhoticCity.png)
* [Kaelen character concept](ConceptArt/Characters/Kaelen/Kaelen.png)
* [Kaelen voice concept](ConceptArt/Characters/Kaelen/KaelenVoiceConcept.wav)
* [Lysara character concept](ConceptArt/Characters/Lysara/Lysara.png)
* [Lysara voice concept](ConceptArt/Characters/Lysara/LysaraVoiceConcept.wav)