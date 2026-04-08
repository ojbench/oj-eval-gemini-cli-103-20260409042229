#ifndef GAME_H
#define GAME_H

#include <string>

struct Node;
struct GameState;
class Card;
class Pile;

/**
 * Skill card type
 * MULTIPLIER: Increases the score multiplier for the next score card
 * HEAD_BUTT: Moves the card at the bottom (tail) of the discard pile to the top (head) of the draw pile
 */
enum SkillCardType {
    MULTIPLIER,
    HEAD_BUTT,
};

/** 
 * Card base class
 */
class Card {
public:
    explicit Card() = default;
    virtual ~Card() = default;
    virtual void play(GameState& game_state) = 0;
    virtual bool isPowerCard() const { return false; }
};

/** 
 * Score card class
 */
class ScoreCard: public Card {
private:
    int point_;
public:
    explicit ScoreCard(int point);
    void play(GameState &game_state) override;
    ~ScoreCard() override = default;
};

/** 
 * Skill card class
 */
class SkillCard: public Card {
private:
    SkillCardType type_;
public:
    explicit SkillCard(SkillCardType skill_card_type);
    void play(GameState &game_state) override;
    ~SkillCard() override = default;
};

/**
 * Power card class
 */
class PowerCard: public Card {
private:
    int plus_count_;
public:
    explicit PowerCard(int plus_count);
    void play(GameState &game_state) override;
    bool isPowerCard() const override { return true; }
    ~PowerCard() override = default;
};

/** 
 * Linked list node structure
 */
struct Node {
    Card* card;
    Node* next;
    Node(Card* c) : card(c), next(nullptr) {}
};

/** 
 * Pile class
 */
class Pile {
private:
    int size_;
    Node* head_;
    Node* tail_;

public:
    friend void outShuffle(GameState&);
    friend void inShuffle(GameState&);
    friend void oddEvenShuffle(GameState&);
    friend class GameController;
    friend class SkillCard;

    Pile();
    ~Pile();

    int size() const {
        return size_;
    }

    bool empty() const {
        return size_ == 0;
    }

    void appendCard(Card* card);
    void push_back(Node* node);
    void push_front(Node* node);
    Node* pop_front();
    Node* pop_back();
    Node* remove_at(int index);
};

/**
 * Game state structure
 */
struct GameState {
    Pile hand_{};            // Hand pile
    Pile draw_pile_{};       // Draw pile
    Pile discard_pile_{};    // Discard pile
    int total_score = 0;
    int multiplier = 1;
    int power_plus = 0;
};

void outShuffle(GameState &game_state);
void inShuffle(GameState &game_state);
void oddEvenShuffle(GameState &game_state);

/**
 * Game controller class
 */
class GameController {
private:
    GameState game_state_;
    void (*shuffle_)(GameState&);
public:
    explicit GameController(int mode);

    void draw();
    void play(int card_to_play);
    void finish();
    void shuffle();
    int queryScore();

    int queryDrawPileSize() const {
        return game_state_.draw_pile_.size();
    }

    int queryHandSize() const {
        return game_state_.hand_.size();
    }

    int queryDiscardPileSize() const {
        return game_state_.discard_pile_.size();
    }

    Pile& drawPile() {
        return game_state_.draw_pile_;
    }
};

// ================= 洗牌函数实现 ===================

void outShuffle(GameState& game_state) {
    while (!game_state.discard_pile_.empty()) {
        Node* node = game_state.discard_pile_.pop_front();
        game_state.draw_pile_.push_back(node);
    }
}

void inShuffle(GameState& game_state) {
    Pile temp;
    while (!game_state.discard_pile_.empty()) {
        Node* node = game_state.discard_pile_.pop_front();
        temp.push_front(node);
    }
    while (!temp.empty()) {
        Node* node = temp.pop_front();
        game_state.draw_pile_.push_back(node);
    }
}

void oddEvenShuffle(GameState& game_state) {
    Pile odd_pile;
    Pile even_pile;
    int index = 1;
    while (!game_state.discard_pile_.empty()) {
        Node* node = game_state.discard_pile_.pop_front();
        if (index % 2 == 1) {
            odd_pile.push_back(node);
        } else {
            even_pile.push_back(node);
        }
        index++;
    }
    while (!odd_pile.empty()) {
        Node* node = odd_pile.pop_front();
        game_state.draw_pile_.push_back(node);
    }
    while (!even_pile.empty()) {
        Node* node = even_pile.pop_front();
        game_state.draw_pile_.push_back(node);
    }
}

// ================= Card Class Implementation ===========================

ScoreCard::ScoreCard(int point) : point_(point) {}

void ScoreCard::play(GameState &game_state) {
    game_state.total_score += (point_ + game_state.power_plus) * game_state.multiplier;
    game_state.multiplier = 1;
}

SkillCard::SkillCard(SkillCardType skill_card_type) : type_(skill_card_type) {}

void SkillCard::play(GameState &game_state) {
    if (type_ == MULTIPLIER) {
        game_state.multiplier++;
    } else if (type_ == HEAD_BUTT) {
        if (!game_state.discard_pile_.empty()) {
            Node* node = game_state.discard_pile_.pop_back();
            game_state.draw_pile_.push_front(node);
        }
    }
}

PowerCard::PowerCard(int plus_count) : plus_count_(plus_count) {}

void PowerCard::play(GameState &game_state) {
    game_state.power_plus += plus_count_;
}

// ================= Pile Class Implementation ===========================

Pile::Pile() : size_(0), head_(nullptr), tail_(nullptr) {}

Pile::~Pile() {
    Node* curr = head_;
    while (curr) {
        Node* next = curr->next;
        delete curr->card;
        delete curr;
        curr = next;
    }
}

void Pile::appendCard(Card* card) {
    Node* node = new Node(card);
    push_back(node);
}

void Pile::push_back(Node* node) {
    if (!node) return;
    node->next = nullptr;
    if (empty()) {
        head_ = tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    size_++;
}

void Pile::push_front(Node* node) {
    if (!node) return;
    if (empty()) {
        head_ = tail_ = node;
        node->next = nullptr;
    } else {
        node->next = head_;
        head_ = node;
    }
    size_++;
}

Node* Pile::pop_front() {
    if (empty()) return nullptr;
    Node* node = head_;
    head_ = head_->next;
    if (!head_) tail_ = nullptr;
    size_--;
    node->next = nullptr;
    return node;
}

Node* Pile::pop_back() {
    if (empty()) return nullptr;
    if (size_ == 1) {
        Node* node = head_;
        head_ = tail_ = nullptr;
        size_ = 0;
        return node;
    }
    Node* curr = head_;
    while (curr->next != tail_) {
        curr = curr->next;
    }
    Node* node = tail_;
    tail_ = curr;
    tail_->next = nullptr;
    size_--;
    return node;
}

Node* Pile::remove_at(int index) {
    if (index < 1 || index > size_) return nullptr;
    if (index == 1) return pop_front();
    Node* curr = head_;
    for (int i = 1; i < index - 1; ++i) {
        curr = curr->next;
    }
    Node* node = curr->next;
    curr->next = node->next;
    if (node == tail_) {
        tail_ = curr;
    }
    size_--;
    node->next = nullptr;
    return node;
}

// ================= Game Controller Class Implementation ======================

GameController::GameController(int mode) {
    if (mode == 1) shuffle_ = outShuffle;
    else if (mode == 2) shuffle_ = inShuffle;
    else if (mode == 3) shuffle_ = oddEvenShuffle;
    else shuffle_ = nullptr;
}

void GameController::draw() {
    for (int i = 0; i < 5; ++i) {
        if (game_state_.draw_pile_.empty()) {
            if (!game_state_.discard_pile_.empty()) {
                shuffle();
            } else {
                break;
            }
        }
        if (!game_state_.draw_pile_.empty()) {
            Node* node = game_state_.draw_pile_.pop_front();
            game_state_.hand_.push_back(node);
        }
    }
}

void GameController::play(int card_to_play) {
    Node* node = game_state_.hand_.remove_at(card_to_play);
    if (node) {
        Card* card = node->card;
        card->play(game_state_);
        if (card->isPowerCard()) {
            delete card;
            delete node;
        } else {
            game_state_.discard_pile_.push_back(node);
        }
    }
}

void GameController::shuffle() {
    if (shuffle_) {
        shuffle_(game_state_);
    }
}

void GameController::finish() {
    while (!game_state_.hand_.empty()) {
        Node* node = game_state_.hand_.pop_front();
        game_state_.discard_pile_.push_back(node);
    }
}

int GameController::queryScore() {
    return game_state_.total_score;
}

#endif //GAME_H