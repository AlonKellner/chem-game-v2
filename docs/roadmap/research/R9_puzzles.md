# R9: how puzzle games teach, and the learning evidence

**Stage:** 677 (2026-12-21). Gathered by a research agent for `docs/roadmap/PUZZLES.md`; kept as gathered, not reviewed
line by line. READ: the agent opened the source and read the passages it cites. ABSTRACT: the abstract alone. SNIPPET: a
search extract alone.

## Corrections to the brief
- **Zachtronics and the other designers use opposite methods (4, 7).** Barth designed most puzzles without knowing a solution. Hazelden and Traynor pick one interaction and force it.
- **Long & Aleven (9)** found that DragonBox students learned less than tutor students. They did not show that it teaches nothing.
- **Tutorials (10)** helped only in the complex game, Foldit.
- **Interleaving and mastery learning (13, 14)** both have serious contrary evidence.

## A. Puzzle games

**1. Blow / ten Bosch**
- **IndieCade 2011 talk, READ (press report, not a transcript).** To design a good puzzle, create a situation, find its "truth" and use that. "Even if I suck as a game developer… it will still be good in some way, because the truth is valuable." He also likens surprise to "the information content of a message."
  https://gamedeveloper.com/design/indiecade-inside-jonathan-blow-s-puzzle-design-process
- **Minimal puzzles, READ (reporting a Time interview).** "I decided the levels shouldn't have lots of red herrings, and that the puzzles should be minimal." On The Witness: "I wanted extreme clarity, at least around the first layer of puzzles."
  https://gamedeveloper.com/design/how-jonathan-blow-found-the-roots-of-i-the-witness-i-inside-i-braid-i-
- **Teaching by early panels, READ (journalist's description).** "Players learn lessons and patterns by completing early line-tracing puzzles." Blow also showed two alternative paths, only one of which is needed.
  https://www.engadget.com/2014-06-12-the-witness-and-the-joy-of-intuition.html

**2. Portal: READ (fan-wiki transcript of the in-game developer commentary)**
https://theportalwiki.com/wiki/Portal_developer_commentary
- **Layering:** "Portal is effectively an extended player training exercise." (Robin Walker)
- **Gating:** "This kind of gating, in which a solid understanding of key gameplay concepts is required for success, helped standardize the learning curve of the game tremendously." The puzzle was built so that stumbling around "will virtually always lead to a dead end." (Walker)
- **Too much at once:** one chamber "introduced too many new concepts at once", so "we inserted two test chambers before this one." (Chris Chin)
- **One solution early on:** "For training purposes, there's generally just one correct solution to these early puzzles." A clever bypass that skipped the lesson counted as "a failure" and was blocked.
- **Weekly playtests, READ:** "we playtested our game every single week." (Kim Swift)
  https://www.gamedeveloper.com/business/still-alive-kim-swift-and-erik-wolpaw-talk-portal

**3. Nintendo: READ (the original interview)**
- Hayashida's four steps are: learn the mechanic, use it in a slightly harder scenario, then "something crazy happens that makes you think about it in a way you weren't expecting", then "demonstrate, finally, what sort of mastery you've gained over it." He compares this to *kishoutenketsu*.
  https://www.gamedeveloper.com/design/the-structure-of-fun-learning-from-i-super-mario-3d-land-i-s-director

**4. Zachtronics: READ (Barth's own SpaceChem postmortem)**
https://www.gamedeveloper.com/design/postmortem-zachtronics-industries-i-spacechem-i-
- **No designed solution:** "we were able to design almost all of the puzzles without knowing how they might be solved", while making sure each "could not be solved by repeating a previous solution."
- **Histograms:** they replaced leaderboards, which only tell most players "that you suck." Three "antagonistic metrics" (cycles, symbols, reactors) mean that optimising one usually hurts the others.
- **Drop-off:** an "oppressive 40+ hour difficulty curve that only 2 percent of players reach the end of." He calls it an error to assume that puzzle games "need to be difficult and long to be good", and to block the story behind hard puzzles.
- **Too much detail:** "We exposed too many details too quickly."

**5. Obra Dinn: READ (Pope interviewed in Japanese; my translation)**
https://automaton-media.com/articles/interviewsjp/20190719-97599/2/
- Papers, Please taught him to give right/wrong feedback quickly. Immediate confirmation, however, would let players try entries in turn until one is right.
- People cheat once they notice they can, even if they would rather not. Sets of three were "my answer", making guessing harder than solving honestly.
- He considered pairs, but a friend insisted on three. The final fates are confirmed in pairs because the count does not divide by three.
- He admits many players still guessed some crew, and that he made it too hard because clues were easy to miss.

**6. Outer Wilds: READ**
- The team wanted players only to "collect knowledge about the world they're exploring." Key places are reachable only once you know how.
  https://www.gamesradar.com/the-making-of-outer-wilds
- Beachum describes "knowledge being the only real thing of value in this world."
  https://www.gamedeveloper.com/design/live-die-repeat-how-i-outer-wilds-i-piques-curiosity-in-an-ambivalent-solar-system
- Verneau: to be motivated by curiosity "it had to be non-linear, otherwise we are telling them what to do." They also had a rule never to show a place you cannot reach.
  https://www.sportskeeda.com/esports/news-this-tin-can-hurtling-space-outer-wilds-developers-talk-camping-space-exploration-making-breaking-things

**7. Practical puzzle-making: all READ**
- **Hazelden, A Monster's Expedition.** The starting point is "a single interaction, or chain of interactions… that I think is an interesting consequence of the mechanics." A session may yield a dozen puzzles, of which "we'll only use the one or two most interesting versions." The same team interview says: "if you're stuck on one puzzle, there's usually another elsewhere that you can try instead."
  https://www.gamedeveloper.com/game-platforms/the-relaxing-open-world-puzzle-design-of-i-a-monster-s-expedition-i-
- **Traynor, Patrick's Parabox (GDC 2024 slides).**
  - "Find an interaction and force it."
  - "To showcase/communicate, not challenge/stump."
  - "Made puzzles as easy as possible while still showing their idea."
  - Smooth the curve by "Insert, modify, delete, reorder, optionalize."
  - "364 shipping puzzles, over 600 unused drafts."

  https://media.gdcvault.com/gdc2024/Slides/GDC+slide+presentations/Traynor_Patrick_SystemCentricPuzzle.pdf
- **Teikari, Baba Is You.** Almost every level had an unintended solution. He reworked levels so that an alternative "still showcases the interesting bits", and some alternatives became their own levels. Levels he found too easy "mostly turned out to be very very difficult."
  https://mcvuk.com/development-news/when-we-made-baba-is-you/

**8. Hints**
- **InvisiClues, READ (a historian's account).** Answers were "a series of graduated steps to be developed one at a time, from gentle nudge to the complete solution." Dummy questions discouraged browsing and hid what was in the game.
  https://www.filfre.net/?p=625
- **A Monster's Expedition, SNIPPET.** An opt-in hint feature was added after release. Hazelden is reported as wishing it had been there from the start.
  https://toucharcade.com/2024/07/19/draknek-interview-lok-digital-thinky-puzzle-games-sokobond-express-mobile-steam-deck-apple-arcade

**9. DragonBox**
- **Symbols fade in, READ (a review).** Pictures become letters, then plus and equals signs appear, then the trays vanish. Children "may not even know they're learning algebra at first."
  https://geekdad.com/2012/06/dragonbox/
- **Long & Aleven 2017, ABSTRACT.** 190 students in grades 7–8 had five class periods with one system. DragonBox students "solved many more problems and enjoyed the experience more, but the students who used Lynnette performed significantly better on the post-test" (on paper).
  https://doi.org/10.1145/3057889
- **Aleven's suspected reason, READ.** "The game provides too much 'scaffolding'": it prompts the matching step on both sides, and players never devise an equation.
  https://www.cmu.edu/homepage/computing/2014/spring/fun-and-games.shtml

**10. Foldit**
- **Cooper et al. 2010, READ.** Levels are built so that "using the newly introduced concepts is the easiest way to reach the goal score." The team ran think-aloud rounds of 3–5 people, then worked on the levels with the largest drop-off. Removing one level opened a large completion gap further on, and restoring it closed the gap.
  https://homes.cs.washington.edu/~zoran/foldit-fdg10.pdf
- **Andersen et al. 2012, READ.** Over 45,000 players and three games.
  - In Foldit, in-context tutorials gave 75% more levels played and 29% longer play than no tutorial. Against an up-front manual the gains were 40% and 16%.
  - The two simpler games showed no significant engagement gain.
  - Restricting players' freedom did not improve engagement in any game.
  - On-demand help was good in Foldit, neutral in one game and harmful in the other.

  https://grail.cs.washington.edu/projects/game-abtesting/chi2012/chi2012.pdf

## B. Learning evidence

**11. Problem first**
- **Sinha & Kapur 2021, ABSTRACT.** Across 53 studies and 166 comparisons, g = 0.36 [0.20, 0.51] in favour of problem first. High-fidelity designs gave 0.37–0.58. The trend reversed for grades 2–5 and for domain-general skills. They also give a bias-adjusted 0.87; I would cite 0.36.
  https://doi.org/10.3102/00346543211019105
- **Schwartz & Bransford 1998, READ.** Analysing contrasting cases and then hearing the lecture led to better predictions about a week later than any control. One control was analysing the cases twice with no lecture, so the explanation still matters.
  https://www.wright.edu/sites/www.wright.edu/files/uploads/2017/Feb/event/Schwartz_Bransford_1998_TimeForTelling.pdf

**12. PhET: READ**
- "Implicit scaffolding guides without students feeling guided", through affordances, constraints, cueing and feedback. The support is a framework plus interview data, not an effect size.
  https://arxiv.org/abs/1306.6544

**13. Desirable difficulties**
- **Bjork & Bjork 2011, READ.** Vary conditions, interleave, space and test. Without the background knowledge to respond, "they become undesirable difficulties."
  https://bjorklab.psych.ucla.edu/wp-content/uploads/sites/13/2016/04/EBjork_RBjork_2011.pdf
- **Rohrer et al. 2020, ABSTRACT.** 54 classes sat an unannounced test one month later: 61% versus 38%, d = 0.83.
  https://doi.org/10.1037/edu0000367
- **Contrary evidence: Kremer et al., ABSTRACT.** A year-long trial in Nigeria raised short-term scores by 0.28 SD "but had no effect on cumulative end-of-year assessments."
  https://www.nber.org/papers/w31853

**14. Mastery learning**
- **Kulik et al. 1990, ABSTRACT.** 108 evaluations showed positive effects, stronger for weaker students. Self-paced versions often reduced course completion.
  https://doi.org/10.3102/00346543060002265
- **Effect size, READ in a secondary review.** The average was 0.52 over the 103 studies with exam scores, or 50th to 70th percentile.
  https://dash.harvard.edu/server/api/core/bitstreams/7312037e-71ba-6bd4-e053-0100007fdf3b/content
- **Contrary evidence: Slavin 1987, READ.** "Essentially no evidence" of benefit on standardised measures (median +0.04), and moderate effects on experimenter-made tests.
  https://www.gwern.net/doc/psychology/1987-slavin.pdf
- **Bloom's "2 sigma", READ.** That figure was for tutoring; he listed mastery learning at 1.0. The tutoring figure rested on two students' dissertations.
  https://www.educationnext.org/wp-content/uploads/2024/03/ednext_XIV_2_von_hippel.pdf

**15. Gaming the system: Baker et al. 2004, READ**
- Examples are asking for help repeatedly until the answer appears, and entering "1,2,3,4,…". No other off-task behaviour was "associated nearly so strongly with reduced learning." This is a correlation.
  https://hci.rwth-aachen.de/materials/conferences/CHI2004/1p383.pdf

## C. Chemistry games and labs
- **ChemCollective, READ.** Tasks include identifying metals by density and finding an unknown concentration. "Automatically graded activities provide randomly generated unknown solutions", with feedback on common errors.
  https://chemcollective.org/autograded
- **Beyond Labz, READ.** An open bench with practice unknowns or assigned ones. I did not find how answers are checked.
  https://beyondlabz.freshdesk.com/support/solutions/articles/63000265111-inorganic-the-laboratory
- **Collisions, SNIPPET.** Players build ionic compounds to "satisfy the target ratios in five challenge levels." I found no efficacy study.
  https://educators.brainpop.com/bp-game/collisions-ionic-bonding

## Not supported (leave out or check by hand)
- A transcript of the IndieCade talk, or Blow himself explaining The Witness's panel sequences.
- Why Outer Wilds has a rumour log.
- Professor Layton hint coins (not researched).
- How the hints in A Monster's Expedition are graded.
- Hazelden on optional hard levels. Only Traynor's "optionalize" supports that.
- Barth on Opus Magnum specifically; everything in item 4 is about SpaceChem.
- The DragonBox results in Long & Aleven's 2014 paper. I could not open it, so cite the 2017 one.
- SpaceChem's classroom outcomes. An educators' guide exists, but I found no evaluation.
- Chemicus and Legends of Learning (not researched).
