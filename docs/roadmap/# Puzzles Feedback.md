# Puzzles Feedback
About the visualization of temperature: I prefer simple HUD like iconography, to make it obviously distinct from the smoothly rendered physical space. So a glow kind of goes against that. It could be fine if an icon appeared above it and the icon glowed withing the confines of the HUD element, but not on if the glow is over spectrally rendered positions.
Perhaps above each vessel there should be a line of animating icons, each with it's own meaning and content, one icon may be a temperature with an increasing/decreasing animation, another might be pH with an increasing/decreasing animation of its own, and the same could be done for mass or volume, another could be a significant reaction or interaction, each with an indication of whether they are releasing or consuming energy. In the reaction details, we'll see how it affects each of the other metrics (temp, pH, vol, mass), but only those it actually affects, as well as a simplified represenation of the process, formula for a reaction, but a simple notation for dissolving or melting or evaporating or whatever else.

Now, let's get to the actual puzzles:

## Part one: mixing and separating
### Pour it all, or a little at a time
1. LGTM
2. LGTM
### What water takes, and what it leaves
3. LGTM
4. LGTM, it does bring a problem into question: can we stir with a full cup? I think the stir should happen, but be constrained to some margin from the brim, so a cup almost fill could not get the full power of a stir. If the liquid is close to the brim, we should fallback into a gentle stir, which doesn't change the liquid surface gemoetry, just a slow introduction of turbulence into the liquid, like a stir bar which is not strong enouch to disturb the surface.
5. LGTM
### Wait, or stop it on the paper
6. LGTM, this level is also the one where we should introduce the speedup, so players won't have to wait the lab time in real life
7. LGTM
8. LGTM
9. LGTM
10. LGTM
### A liquid gets full
11. LGTM. We should make sure the player thinks of 3 here, perhaps in 3 the poweders are put together on a scale, and they say together 10g, then here it's the same setup, the salt is alone on the scale and says 10g, but this time - it doesn't work. This should remind the player of 3, and they should realize that having two salts made that work, but here that won't work.
12. LGTM. Here we can again use the scale as a way to communicate - this is like 3 and 11.
13. LGTM
14. LGTM. Cool test!
### Ice, water and steam
15. Perhaps the goal of this experiment is to highlight the 0 and 100 pauses. Perhaps we can seal two tubes or jars, both with some water and mostly air. Then the puzzle becomes "make one tube over 105 celsius, and the other below -5 celsius", and the player can see the temperature rise/fall, then pause when the states change, and only then proceeds beyond. The tubes should have enough air to make pressure not a big part of this. Anyway, it's the same structure of puzzle.
16. The goal could be hold for something longer than 5 minutes, it could be an hour. Maybe we need to have the same setup as 15, but add the buffer water as the idea here. Have small sealed tubes, and larger beakers and a tap of water. Then the solution is to fill the beakers, place the tubes in the beakers, then place one beaker in the bath and one beaker on the burner. This way we get a held temperature. The beaker should be large enough to prolong the held temperature enough. The tubes should have lower amounts of water, low enough to not being close to hold long enough for the puzzle solution, but enough water to make the state pause significant and spottable in 15, so when 16 is presented - it's still fresh in their minds. Having a larger buffer is the insight, boiling holds 100, freezing holds 0. If needed, we can make the wait longer, "hold for 1 hour" or something like that, whatever's necessary to make the buffer solution clearly the correct one, and not putting the sealed tubes in and out of heating or cooling every minute or so.
### How much room
17. LGTM
18. This is a really good puzzle, but perhaps we need a first puzzle which is just to sort by mass when the volumes are equal, and only then sort by density, because those are two logical jumps. In fact, I might want one where the volume is the same and we need to sort by measuring them on a scale, then another one where the mass is the same and we need to sort different volumes by measuring them with a displacement jar, and then have this as the last one where we combine volume and mass to calculate density. The game should aid with this. There should be a displacement jar on a scale, which acts as a density measurement tool, combining mass and volume. When a bead is put in, both the displacement and the mass are measured and displayed. Then the player can look at the numbers and can calculate the density. The volume should be simple whole numbers, to make the mental math simpler with a glance. The set of those three puzzles together is awesome and teaches a lot. In fact, all three puzzles may have the combined jar and scale setup, and the player uses that setup to see the mass and the volume, but on the first puzzle they will all have the same volume (a nice whole number, like 10ml), then one where they will all have the same mass (a nice whole number, like 10g), and one where they will all have different volumes and masses (the volumes will be nice whole numbers, but each one different). It might even be just a single puzzle with three sets to sort, each shows when you complete it correctly or when you make an obvious mistake, like all puzzles.
19. LGTM. Do we want to highlight that the concentration can change with some gradient/profile? Then the bead will truly hang and not just move very slowly. What do you think? Is this a part of this puzzle? If so, perhaps stirring is not the solution, but we actually need to create a gradient without stirring. WDYT?
20. We need a good ballon visualization to sell this, something which will look convincing enough, more than just a sphere. Perhaps we can model a balloon and create geometries in advance with a simulation? Calculate the gemoetries for difference volumes, then use those in runtime. One more thing we need to worry about, the balloon bursting (due to heat or capacity). When the balloon bursts I want it to stop filling and release its contents, it should look different somehow, perhaps we can add a hole to the balloon the the simulation geometries and use that when it bursts. Also, we want the balloon transparency and optical properties to be just like any other beaker, and also change according to the stretch of the balloon (more volume stretches it thinner and it becomes less absorbing).
### Heat makes room
21. LGTM
22. Pretty good. Perhaps we could do the classic thing of starting it the wrong way around, have the salt cup on the burner and the saltpetre cup off it, then the solution starts with replacing their positions, and then turning on the gas and adding water to the salt cup. Would that work with the constraints of this puzzle?
23. LGTM
### Cold gives back, fire gives back
24. This gives the player the option to boil it off, which should not be allowed, we want to highlight that cooling brings out crystals, if there's a burner and the player can just use it and deplete the water, it defeats the purpose. Remove the burner. It's really an introduction anyway.
25. LGTM
26. LGTM
27. This means we need a pipette, to accurately and simply get a few drops from one place to another, with little waste and complication. I think in this puzzle we want to restrict the weight as a way of classification. It could be a recurring puzzle, classifying salt water from water using different methods, and the volume/mass/density track could have a puzzle like that which uses weight with a scale, and we might even have one which uses extra salt with samples and dissolving as an indicator, and then this one will be a new approach - sample and boil as an indicator, which is a very nice idea. Some puzzles should make measurements trivial, while others should restrict them to instruments. In any case - the puzzle, indicators and instruments should help the player, without giving away the solution and bypassing the lesson of the puzzle.
28. LGTM, a difficult but clever and ingenious test, love it
### Cold from salt
29. LGTM. As I said, a glow could be too invasive, it should be clearly HUD indications, and they may glow - but nothing fuzzy or soft over spectrally rendered pixels, it make it hard to understand which part is which.
30. This is really good, because it brings back something we already saw, which is dissolving salt and saltpetre in water, but it brings out something different to our attention. This means it's actually an introduction of sorts, but anyway - it's a really good one.
31. LGTM. Clever, funny, witty and a very nice show-off. Amazingly done!
## Part two: acids and bases
### A base undoes acid
32. LGTM
33. LGTM
34. LGTM. Make sure that the piles and water beakers cannot be moved, to make sure that the player doesn't try to make them share the water evenly before sharing the acid evenly, because that would send the wrong message.
35. LGTM
36. LGTM
### A little of a cup tells about all of it
37. LGTM. Again, we need pipette for these
38. LGTM
39. LGTM
40. LGTM. Table salt is a molecule, so it should have a subscript and a hover details view as hints, with the compendium page and the reactions encountered as even further hints. Love it.
41. LGTM. Maybe too similar to 38? Not sure. Perhaps we need just one more thing to classify to drive it home. Maybe saltpetre water? Not sure. What do you think?
42. LGTM
### pH and the dye
43. LGTM
44. Wouldn't water be greenish? That would be enough to classify, wouldn't it? Is there a dye which is better suited for this puzzle? Because if it has 3 different colors for acids bases and water, the puzzle is trivial. Other than that, I like the puzzle idea.
45. Same as 44, like the puzzle idea if the dye works as we want it to work.
46. LGTM
47. LGTM
48. Same problem as 44 and 45, we need to know it works as we think it works, if it does - we're good, otherwise, we need to think of an alternative. Other than that, a really good puzzle.
49. LGTM
### Strong acids and weak ones
50. LGTM
51. LGTM
52. LGTM. Perhaps we can even aim for a stronger pH in the strong acid cup? Just to nail down the idea. Will it even work?
53. LGTM. Perhaps it would require more thinking if the limitation was that you only have one chance to put chalk into the big cup (while being able to a couple of samples from it), and you can't measure the chalk afterwards. Then the only way is to sample the big cup, test it, and use it for the full calculation, as you explained. Anyway, the game should have a calculator here which asks the player for two numbers: "chalk dissolved per 1ml of vinager (g)" and "vinager volume (ml)", the calculator will multiply the two and give the final number of "chalk amount (g)". This will make the calculation easier and more accessible. Throughout the puzzles I want these calculator helpers to be there, helping and guiding players with calculations. Eventually, I'd want them to create these calculators on their own, but when teaching things for the first time, I want to provide the calculator for them. This does mean that we need a calculator system, which allows the player and puzzles to define calculators with variables, and then the player may fill the values they measure and get the results they need. Calculators should be flexible enough that in the future, they may be used as values for controllers/monitors/sensors and whatever signal we want. If we want a threshold to be dynamically calculated, it should be possible with a calculator. This means that a variable of a calculator may be tied to a measured property, either typed manually, or collected from an instrument, or collected directly from the element when the puzzle allows that information to be viewed freely.
54. LGTM
### Two clear waters make a solid
55. LGTM
56. It's a good puzzle, I'm just not sure if we have the setup for this in previous puzzles. I want baryta water and that insoluble salt to be things the player has encountered before, so they are not completely new for them. Perhaps a puzzle where this salt is used instead of sand or something? And another puzzle where we create that salt type? Perhaps a puzzle where we have a bunch of acids and a bunch of bases and we have a list of target solids to create as the start of this section. It's a good introduction to creating solids, and teaches the player about how liquids combine into solids, including creating this new insoluble salt for the first time. What do you think? How can we make this section more player friendly?
57. LGTM. A very nice test, combining a bunch of learned skills.
### A salt is two halves
58. LGTM. A good puzzle. Perhaps this should be the complex version of the puzzle I described on 56's feedback. That puzzle could just have a bunch of paired liquids and shuffled goal materials, so it's more of seeing the result and putting it in the correct goal, while this puzzle has them mixed up, and the player needs to logically deduce which is needed for creating what.
59. LGTM
60. LGTM. It's complex, maybe the puzzle name needs to be more suggestive of the solution, something like "order matters" or something like that, to guide the player toward the solution of changing the order of pouring. Read through the names of the rest of the puzzle and try to make sure that puzzle names help the player, hinting toward the correct direction, without completely giving away the puzzle.
61. LGTM. Same puzzle name problem here, it could be better, for example "Strong salts" or "Strong half" or something like that. Try to think of something better.
### Which metals acid takes
62. LGTM
63. LGTM. This might need some setup, we have never done oxidizing, so perhaps another stage should be about oxidizing metals with heat? Just to introduce the subject? Maybe a bunch of powders and asking the player to oxidize all of them by heating, just to see it. Then here it feels more reasonable to try. Maybe we should even introduce it with copper oxide beside copper powder and a level which asks for just the unoxidized copper, and the solution is to dissolve it in acid, making it blue and then filtering to get the unoxidized copper. This gives a clue as to what we need - we need oxidized copper to make blue crystals, but we only have unoxidized copper, oxidizing is done with heating, and then the steps are more reasonable to deduce.
64. When red copper is put into an acid nothing happens. With this in mind, it feels like 62 said nothing about the interaction of red copper and the acid with iron, because the iron took no part in the interaction. What we need is to show that individually black copper powder and iron powder both dissolve into the acid, but together only the iron powder dissolves, and maybe the black copper powder is cleaned and becomes red? Then it's more reasonable to assume that putting iron into the blue liquid will extract red copper. We need to extensively refine the setup toward this one. Currently it's a very large leap which feels strange and unfair. The puzzle is good given we nail the setup. We might also want to introduce the principle or property which makes a metal more or less willing at this stage, to make the theory clear. As usual the actual underlying principles should be optionally explained in depth.
### Bases bring metals out, acids take them back
First of all - love the extra tools for the player. However - I think we might want to introduce some tools for the player even earlier. Tools should be something we introduce every once in a while, they may recure, or just be there for a couple of sections. Their goal is to make the life of the player easier when they need to do a technical job. A good example for that could the a table of densities for the density levels, they should list the densities of materials which are used in the levels, like aluminum, iron and lead in "How much room". It's a very good thing, we should introduce more tools with more technical info more often.
65. LGTM. The name of the section gives the player a nice direction for the solution. Very well done.
66. LGTM. Kind of mind boggling to think about, how is it that doing the reaction with a small quantity before adding to the rest changes anything? Could we have more precedence for this? Because this is very counter intuitive right now. I want to make it easier to understand. The title of "Make your own helper" assumes that the player knows that the blue flakes would be of help here. I want the player to see at least once before the process of adding caustic soda to get blue flakes from brownish water, and the process of using blue flakes to take iron out. If the player knows both, their concatenation is an interesting consequence, but it should be very carefully prepared such that the player knows the individual steps and then combine them in a non trivial manner.
67. LGTM. As long as that information can be deduced from the information on the planning tools in this section, it's fine.
68. LGTM
69. LGTM
### Gases that hurt, and the hood
70. LGTM. I think we should introduce the basic safety equipment (gloves, goggles, a mask) at an earlier stage. Something like a level with potent acids and super heated crucibles that need to be moved from their initial positions and placed in specific positions. This teaches the basic mechanics of moving stuff, but also safety equipment. It could be just a single puzzle which asks to move elements from one side of the lab to the other, one is an empty beaker, one filled with a dangerous acid, and one super heated. Then the player will be asked to always put on safety equipment. The player may do as they wish from that point on. Then, this stage is an extension of that to gases and fume hoods. And one more thing, I want the game to have the following list of personal safety equipment: 1) goggles (eyes), 2) lab coat (body), 3) gloves (hands), 4) gas mask (lungs). Each should protect a different thing, and each should have it's own health bar, not a shared health bar. This emphasizes the importance of each individually.
71. LGTM
72. LGTM
73. LGTM. The goal is a bit unprecise, I would like it if the puzzle name would give slightly more direction at the solution, and if the goal was about precise things that can be rigorously defined and measured. I don't like soft goal descriptions which actually have checks with precise definitions.
74. LGTM. Is it really related to this section? What makes this part of "Gases that hurt, and the hood"? There are a couple of puzzles which don't feel like a good fit to that section name. Make sure that the sections are focused and have precise names which describe their puzzles, and that the cohesion between the puzzles in each section is strong.
75. LGTM
76. LGTM
77. This is not well defined. The goals could be intermediate, things like "1g of copper oxide", then "1g of blue flakes", then "1g of red copper", each at a distinct stage. The general goal should not be "all the way round and back", it's vague language which could not be precisely interpreted. Other than that - it's a cool show-off.


This is much much better, great job! With this feedback applied, this is ready for implementation. From here it's just smaller refinements.
One thing I do want to add is puzzles of the following forms:
- "Identify the mysterious powder"
- "Isolate X from the mysterious liquid"
- "Replicate this mysterious gas"
And stuff of the sort. This encourages open ended testing, which is a realistic setup for chemistry and an interesting setup for puzzles. They can fit all over the place, so just come up with a bunch of interesting things you can do with this idea.
