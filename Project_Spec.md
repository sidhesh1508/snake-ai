# VGP230 — Final Project: AI-Powered Snake

**LaSalle College Vancouver | Fall 2026**  
**Course:** VGP230 — 2D Game Development (C++ and raylib)  
**Project weight:** 40% of the final course grade  
**Final presentation:** Thursday, December 17, 2026, at 6:00 p.m.  
**Location:** In person, on campus  
**Submission:** Public GitHub repository, ready by the start of the final presentation

---

## 1. Project Overview

Throughout this course, we have explored how C++ can be used to develop 2D games using raylib. We developed a grid-based Snake game with a resizable grid and discussed several approaches to pathfinding in 2D environments, including Depth-First Search (DFS), Breadth-First Search (BFS), Dijkstra's algorithm, and A*.

For your final project, you will expand the Snake game developed in class into an **AI-powered Snake game**. Your game will support both human-controlled gameplay and an automated gameplay mode, activated when the snake consumes a special power-up fruit.

In automated mode, the snake must navigate toward its next fruit, avoid colliding with its own body, and determine the least expensive route across a grid containing cells with different traversal costs. The AI must recalculate its route at every movement step to account for changes in the game state.

The objective is not simply to make the snake move automatically. You must demonstrate that your AI can make informed navigation decisions in a dynamic, weighted 2D environment.

## 2. Learning Objectives

By completing this project, you will demonstrate your ability to:

- Apply C++ programming concepts and data structures to 2D game development.
- Represent a game environment as a navigable, weighted grid.
- Implement and apply a pathfinding algorithm to a practical gameplay problem.
- Distinguish between the shortest path by distance and the lowest-cost path.
- Integrate automated decision-making with an existing real-time game loop.
- Manage transitions between player-controlled and AI-controlled gameplay.
- Document and present a working software project professionally using GitHub.

## 3. Functional Requirements

### 3.1. Base Snake Game

Your project must build upon the Snake game developed in class. The existing core functionality must remain operational, including:

- A 2D grid with support for different grid sizes. Preserve the resizing capability from the original class project.
- Player-controlled snake movement using the keyboard.
- Fruit spawning and consumption, snake growth, and score tracking.
- Collision detection with the snake's body and the existing boundary rules of your class project.
- Game-over and restart functionality.

Your game must remain fully playable in normal, human-controlled mode. The new AI functionality must not break the original gameplay.

### 3.2. AI Power-Up and Automated Gameplay

Introduce a special power-up fruit that temporarily grants control of the snake to the AI.

The following behavior is required:

1. The game starts in normal, human-controlled mode.
2. Both regular fruit and a visually distinguishable power-up fruit can appear on the grid. Fruits must not spawn on cells occupied by the snake.
3. When the snake consumes a power-up fruit, automated gameplay begins immediately and lasts for **10 seconds** of elapsed gameplay time.
4. During these 10 seconds, the AI takes over the snake's movement. Player movement input must not interfere with the AI.
5. The AI must continue collecting fruit and navigating toward new fruit as they appear. It must not stop after collecting its first fruit.
6. When the power-up expires, control automatically returns to the player without resetting the game, snake length, score, or position.
7. If the snake consumes another power-up during automated gameplay, the countdown resets to 10 seconds.

Display the current gameplay mode and a visible countdown showing the remaining duration of the power-up. Use elapsed time rather than a fixed number of rendered frames to manage the duration.

### 3.3. Weighted Grid and Hotzones

The grid must contain cells with different traversal costs. Normal cells have a traversal cost of **1**, while more expensive cells have higher positive integer costs.

Introduce at least one **hotzone** into the game environment. A hotzone is a region with a high-cost center and progressively lower-cost cells toward its outer edges.

For this assignment, use integer costs ranging from 1 to 5:


| Traversal cost | Cell type                  |
| -------------- | -------------------------- |
| 1              | Normal cell                |
| 2              | Low-cost hotzone cell      |
| 3              | Moderate-cost hotzone cell |
| 4              | High-cost hotzone cell     |
| 5              | Hottest cell               |


The following is an example of a hotzone with a cost of 5 at its center, decreasing by one per orthogonal step until it reaches the normal cost of 1. This is an illustrative pattern; you may design your own hotzone shapes and placement.

```text
1 1 1 1 1 1 1 1 1
1 1 1 1 2 1 1 1 1
1 1 1 2 3 2 1 1 1
1 1 2 3 4 3 2 1 1
1 2 3 4 5 4 3 2 1
1 1 2 3 4 3 2 1 1
1 1 1 2 3 2 1 1 1
1 1 1 1 2 1 1 1 1
1 1 1 1 1 1 1 1 1
```

The weighted grid must satisfy the following requirements:

- Cell costs must be stored as actual game data and used by the pathfinding algorithm, not merely represented by different colors.
- Hotzones and their cost gradients must be visually identifiable. Use color, shading, intensity, or other clear visual indicators, with a legend or another way to communicate the costs.
- Normal cells must have a cost of 1, and hotzones must contain progressively increasing or decreasing integer costs.
- All weighted cells must remain traversable. A high-cost cell is not a wall or obstacle.
- In human-controlled mode, the player can move through cells of any cost normally. Cell costs must not change movement speed, score, or health.
- In AI-controlled mode, the AI must use these costs when choosing its route.
- The cost data and its visual representation must remain consistent when the grid size changes.

You may choose whether your hotzones are placed manually, procedurally generated, or repositioned between games. Multiple hotzones are encouraged but not mandatory.

### 3.4. Automated Pathfinding and Route Optimization

Implement a pathfinding system that automatically navigates the snake toward a fruit. If multiple fruits are present, you may decide how the AI selects its target, provided that it finds a minimum-cost route to the selected target whenever one exists.

Your algorithm must:

- Identify the current location of the snake's head and the location of its target fruit.
- Use the snake's body, including its tail, as an obstacle when planning a route. The head is the starting cell.
- Respect the game's movement and boundary rules. For example, the AI must not introduce diagonal movement or illegal direction changes if they are not allowed in normal gameplay.
- Account for the traversal cost of every cell along a candidate route.
- Select a valid route with the **lowest total traversal cost**, not necessarily the fewest movement steps.
- Recalculate the route immediately before **every individual snake movement step** during automated gameplay, using the current grid, body position, and target fruit.
- Execute only the next movement step from the newly calculated route before repeating the process.
- Recalculate toward the next target after consuming a fruit or when the target changes.

For consistency, the cost of a movement step is the traversal cost of the cell the snake enters. The starting cell is not included in the total route cost.

For example:


| Candidate route | Number of moves | Costs of entered cells | Total cost |
| --------------- | --------------- | ---------------------- | ---------- |
| Route A         | 4               | 1 + 5 + 5 + 1          | 12         |
| Route B         | 6               | 1 + 1 + 1 + 1 + 1 + 1  | 6          |


Even though Route B is longer in terms of movement steps, it is the optimal route in this example because its total cost is lower.

#### Choice of Algorithm

You may choose your own pathfinding algorithm, but it must correctly find minimum-cost paths on a weighted grid.

- **DFS:** Can explore a grid but does not ordinarily guarantee a shortest or minimum-cost path.
- **BFS:** Finds a shortest path by number of steps when all movement costs are equal. Standard BFS does not guarantee a minimum-cost path on a weighted grid.
- **Dijkstra's algorithm:** Finds minimum-cost paths on a grid with non-negative traversal costs.
- *A:** Can find minimum-cost paths when implemented correctly with an appropriate heuristic. For a four-directional, non-wrapping grid with minimum step cost 1, Manhattan distance is one suitable heuristic.

Dijkstra's algorithm or A* is recommended. Another approach is acceptable if you can demonstrate that it consistently satisfies the weighted route requirements. A standard, unmodified DFS or BFS implementation alone will not satisfy this requirement.

#### Handling Unreachable Targets

There may be situations in which the target fruit cannot be reached because the snake's body blocks all valid routes. Your AI must handle these situations gracefully.

If no valid path to the target exists, the AI should attempt a legal, collision-free movement if one is available, then replan on the next step. If no legal movement exists, the normal game-over behavior should occur. Your game must not crash, freeze, or generate an invalid path.

You are expected to find an optimal path for the **current game state**. You are not required to guarantee that the snake can survive indefinitely or predict all possible future body configurations.

### 3.5. Visual Feedback and User Experience

Your game must clearly communicate what is happening to the player. At minimum, display:

- The snake, regular fruit, and special power-up fruit.
- The weighted cells and hotzones, with distinguishable cost levels.
- The current score and gameplay mode (Human or AI).
- The remaining time during automated gameplay.

Visualizing the AI's planned route is strongly encouraged. You may highlight path cells or display a debug overlay with the total cost of the selected route. If you do not include an in-game route visualization, be prepared to demonstrate the calculated path and its total cost during your presentation through other means, such as debug output.

You may customize the art direction, UI, animation, sound effects, and overall presentation of your game. However, additional visual features must not replace the required technical functionality.

## 4. Technical Requirements

- Develop the project using **C++ and raylib**, building on the Snake project developed in class.
- Your pathfinding algorithm must be implemented in C++ as part of your project. Using an external pathfinding library as a replacement for your own implementation does not satisfy this requirement.
- Keep your code readable and appropriately organized. Separate game state, pathfinding, and rendering responsibilities where practical.
- Avoid hardcoding routes or relying on a fixed grid size.
- Make sure the project can be built and run using the instructions provided in your repository.
- You must be able to explain your own implementation, including the algorithm, data structures, cost calculations, and decisions made in your code.

## 5. Submission Requirements

Submit your final project through a **public GitHub repository**. Your repository must be accessible to the instructor without requiring special access and must be ready by the start of your final presentation.

Your repository must contain:

- All required C++ source files and header files.
- The assets and build configuration necessary to run the project, or documented instructions for obtaining required external dependencies.
- A properly formatted `README.md` file.
- At least **one animated GIF** demonstrating the working game. Embed the GIF in your README so it is visible on the repository's main page. The demonstration should show the AI power-up, automated gameplay, and weighted hotzones.

Your `README.md` must include:

1. A brief description of the game and its features.
2. Build and run instructions, including dependencies.
3. Gameplay controls and an explanation of the AI power-up.
4. A description of your pathfinding algorithm, why you chose it, and how weighted cells and body collisions are handled.
5. The animated gameplay GIF (additional screenshots and GIFs are welcome).
6. Credits for any third-party assets, libraries, or code used.

## 6. Final Presentation

**Date:** Thursday, December 17, 2026  
**Time:** 6:00 p.m.  
**Location:** In person, at LaSalle College Vancouver

Come prepared to demonstrate your working game on campus, walk through your GitHub repository, and answer technical questions about your implementation.

Your demonstration must cover:

- Normal, human-controlled Snake gameplay.
- Consuming the AI power-up, the 10-second countdown, and the automatic return to human control.
- Automated fruit collection and replanning as the snake moves and grows.
- A weighted-grid scenario in which the cheapest route is different from the shortest route by number of steps. Show why the chosen route has a lower total cost.
- Avoidance of the snake's body and handling of situations where no route to a fruit exists.
- The game operating with different grid sizes.
- An explanation of the pathfinding algorithm and the relevant C++ code.
- Your public GitHub repository and its README.

Test these scenarios before the presentation. You may include a debug or test mode to make specific scenarios easier to demonstrate, rather than relying entirely on random fruit placement during the live demonstration.

## 7. Grading Rubric

The final project is worth **40% of your overall course grade** and is evaluated out of 100 points before any bonus marks.


| Assessment criterion                | Expectations                                                                                                                                          | Marks   |
| ----------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- | ------- |
| Core Snake gameplay                 | Functional player controls, movement, fruit, growth, scoring, collisions, restart, and resizable grid.                                                | 15      |
| AI power-up and mode switching      | Correct activation, 10-second timer, automated control, repeated fruit collection, and seamless return to human control.                              | 15      |
| Weighted grid and hotzones          | Correct integer cost data, visible cost gradients, proper traversal behavior, and support for different grid sizes.                                   | 15      |
| Pathfinding and route optimization  | Correct minimum-cost route calculation, collision avoidance, legal movements, replanning at every step, and graceful handling of unreachable targets. | 30      |
| Code quality and architecture       | Readable and organized C++ code, appropriate data structures, and reliable integration with the game loop.                                            | 10      |
| Visual feedback and usability       | Clear mode and timer indicators, distinguishable gameplay elements, and a usable game interface.                                                      | 5       |
| GitHub repository and documentation | Public repository, complete source, build instructions, README, and animated GIF.                                                                     | 5       |
| Final presentation                  | Working demonstration, clear technical explanation, and ability to answer questions about the implementation.                                         | 5       |
| **Total**                           |                                                                                                                                                  | **100** |


## 8. Bonus Opportunity — GitHub Portfolio (+5%)

You can earn an additional **5 percentage points on your final project mark** by presenting a professional GitHub profile during your final presentation.

To qualify for the bonus, you must meet **both** of the following requirements:

- Your GitHub profile contains a customized profile README. This is the README from a public repository whose name matches your GitHub username; it appears on your profile page.
- Your profile visibly showcases at least **four projects that you completed during the Fall 2026 term**. The projects should be accessible and clearly identifiable through pinned repositories or links in your profile README.

The final Snake project may count as one of the four projects. The profile README itself does not count as a project.

The purpose of this bonus is to encourage you to begin building a public development portfolio that demonstrates your skills to potential employers. The bonus is subject to applicable college grading policies.

## 9. Final Submission Checklist

Before attending the presentation, make sure you have completed the following:

- [ ] The original Snake game is fully playable using human controls.
- [ ] The grid supports different sizes.
- [ ] The game includes a distinguishable AI power-up fruit.
- [ ] AI control lasts 10 seconds and then returns to the player.
- [ ] The AI continues collecting fruit during the power-up.
- [ ] The grid includes visible hotzones with integer traversal costs from 1 to 5.
- [ ] The AI calculates the cheapest valid route and replans at every movement step.
- [ ] The AI avoids collisions with the snake's body and handles unreachable targets.
- [ ] Gameplay mode and power-up countdown are clearly displayed.
- [ ] The complete project is available in a public GitHub repository.
- [ ] The repository includes a complete README and at least one embedded animated GIF.
- [ ] You have prepared and tested your live demonstration for Thursday, December 17, at 6:00 p.m.
- [ ] (Optional bonus) Your GitHub profile includes a profile README and showcases at least four completed projects from this term.

---

**Remember:** A successful final project must demonstrate more than a working Snake game. It must show that you understand how to represent a weighted environment, implement an intelligent pathfinding system, and integrate that system into a dynamic, playable 2D game.